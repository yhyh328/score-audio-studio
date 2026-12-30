#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>
#include <ImGuiFileDialog.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <span>
#include <vector>

#include "PortAudioHost.hpp"
#include "WavRenderer.hpp"

static PortAudioHost audioHost;
static WavRenderer wavRenderer;

#include "score_audio_studio/playback_runtime/PlaybackEvent.hpp"
#include "score_audio_studio/playback_runtime/PlaybackRuntime.hpp"

namespace playback_runtime =
	score_audio_studio::playback_runtime;

namespace dsp_core =
	score_audio_studio::dsp_core;

#include "score_audio_studio/dsp_core/AudioEngine.hpp"
#include "score_audio_studio/dsp_core/Instruments.hpp"

const std::filesystem::path configDir =
    std::filesystem::path(PROJECT_CONFIG_DIR);

static dsp_core::AudioEngine engine;

static double
	sampleRate{48000.0}, sampleRateBeforeModal{};

static std::uint32_t
	maxBlockSize{8192}, maxBlockSizeBeforeModal{},
	frameCount{4096}, frameCountBeforeModal{};

static std::string jsonScorePath;

static std::vector<std::uint16_t> partIds;

static const std::vector<dsp_core::InstSettings>&
	instrumentPresets = dsp_core::getInstrumentPresets();

static std::vector<dsp_core::InstSettings*> instSettingsVec;

static const char* normTypeArr[] =
{
	"None",
	"SUM",
	"CoeffRMS",
	"SignalRMS"
};

/**
 * Define the time range displayed by the complete canvas width.
 *
 * The left edge represents 0 seconds.
 * The right edge represents 5 seconds.
 */
constexpr double viewSeconds = 5.0;

static double scoreSeconds = 0.0;
static double longestReleaseSeconds = 0.0;
static double renderSeconds = 0.0;

static float masterGain = 1.0f;

static bool isSetAudioConfigs = false;
static bool isImportJsonScore = false;
static bool isImportInstPreset = false;
static std::vector<bool> isSetInstruments{};
static bool isSetRenderSeconds = false;
static bool isPlaying  = false;
static bool isPausing  = false;

struct BenchmarkResult
{
	std::string name;
	double realTime{};
	double cpuTime{};
	double deadlineUs{};
	std::string timeUnit;
};

static std::vector<BenchmarkResult> benchmarkResults;
static std::future<int> benchmarkFuture;
static std::string benchmarkError;
static bool isBenchmarkRunning = false;

void openGUIApplication(GLFWwindow* window);
void setAudioConfigsModal();
void importMusicScore();
void displayParts();
void drawAdsrEditor(dsp_core::AdsrSettings& adsrSettings);
void drawWaveform(
    const char* label,
    std::span<const float> samples,
    float amplitudeRange
);

const std::vector<std::uint8_t> runPlaybackCompiler(
    const std::string& jsonScorePath,
    const double sampleRate
);

const std::filesystem::path wavPath();

int runBenchmarkProcess()
{
#ifndef BENCHMARK_EXECUTABLE_PATH
	return EXIT_FAILURE;
#else
	const std::filesystem::path resultPath{
		BENCHMARK_RESULT_PATH
	};

	std::error_code error;
	std::filesystem::create_directories(
		resultPath.parent_path(), error
	);
	if (error) {
		return EXIT_FAILURE;
	}

	const std::string command =
		"\"" BENCHMARK_EXECUTABLE_PATH "\" "
		"--benchmark_repetitions=5 "
		"--benchmark_report_aggregates_only=true "
		"--benchmark_out=\"" BENCHMARK_RESULT_PATH "\" "
		"--benchmark_out_format=json";

	return std::system(command.c_str());
#endif
}

void loadBenchmarkResults()
{
	benchmarkResults.clear();
	benchmarkError.clear();

	try {
		std::ifstream input(BENCHMARK_RESULT_PATH);
		if (!input) {
			benchmarkError =
				"Benchmark result file was not found.";
			return;
		}

		nlohmann::json document;
		input >> document;

		if (!document.contains("benchmarks")) {
			benchmarkError =
				"Invalid benchmark result format.";
			return;
		}

		for (const nlohmann::json& item : document["benchmarks"]) {
			const std::string runType =
				item.value("run_type", "");
			const std::string aggregateName =
				item.value("aggregate_name", "");

			if (
				runType == "aggregate"
				&&
				aggregateName != "mean"
			) {
				continue;
			}

			benchmarkResults.push_back({
				.name = item.value("name", ""),
				.realTime = item.value("real_time", 0.0),
				.cpuTime = item.value("cpu_time", 0.0),
				.deadlineUs = item.value("deadline_us", 0.0),
				.timeUnit = item.value("time_unit", "")
			});
		}
	}
	catch (const std::exception& exception) {
		benchmarkError = exception.what();
	}
}

void updateBenchmarkProcess()
{
	if (
		!isBenchmarkRunning
		||
		!benchmarkFuture.valid()
		||
		benchmarkFuture.wait_for(std::chrono::seconds(0))
			!=
			std::future_status::ready
	) {
		return;
	}

	const int status = benchmarkFuture.get();
	isBenchmarkRunning = false;

	if (status != 0) {
		benchmarkError =
			"Benchmark process failed with status "
			+
			std::to_string(status)
			+
			".";
		return;
	}

	loadBenchmarkResults();
}

int main()
{
	// Initialize the GLFW library.
	// Must be called before using any other GLFW functions.
	glfwInit();

	// Create a window with a size of 1280x720 pixels.
	// "DSP Playground" will appear in the window title bar.
	// nullptr indicates windowed mode (not fullscreen)
	// and no shared OpenGL context.
	GLFWwindow* window = glfwCreateWindow(
		1280, 720, "DSP Playground", nullptr, nullptr
	);

	// Make the window's OpenGL context current.
	// All subsequent OpenGL calls will affect this window
	glfwMakeContextCurrent(window);

	// Limit rendering to the monitor refresh rate.
	glfwSwapInterval(1);

	// Verify that the compiled ImGui version matches
	// the version of the linked ImGui library.
	IMGUI_CHECKVERSION();

	// Create the main ImGui context.
	// This must be done before using any ImGui features.
	ImGui::CreateContext();

	// Initialize the GLFW backend for ImGui.
	// The second parameter enables automatic installation
	// of keyboard and mouse input callbacks.
	ImGui_ImplGlfw_InitForOpenGL(window, true);

	// Initialize the OpenGL 3 renderer backend for ImGui.
	// "#version 130" specifies the GLSL shader version to use.
	ImGui_ImplOpenGL3_Init("#version 130");

	openGUIApplication(window);

	// Shut down the ImGui OpenGL 3 renderer backend.
	// Releases OpenGL-related resources used by ImGui.
	ImGui_ImplOpenGL3_Shutdown();

	// Shut down the ImGui GLFW platform backend.
	// Cleans up input handling and GLFW-related resources.
	ImGui_ImplGlfw_Shutdown();

	// Destroy the main ImGui context.
	// Frees all memory allocated by ImGui.
	ImGui::DestroyContext();

	// Destroy the GLFW window and its associated OpenGL context.
	glfwDestroyWindow(window);

	// Terminate the GLFW library.
	// Must be called before the application exits.
	glfwTerminate();
}  // main

void openGUIApplication(GLFWwindow* window)
{
    std::array<float, 512> leftWaveform{};
    std::array<float, 512> rightWaveform{};

	while (!glfwWindowShouldClose(window))
	{
		// Process pending window, keyboard, and mouse events.
		glfwPollEvents();

		// Start a new frame for the OpenGL renderer backend.
		ImGui_ImplOpenGL3_NewFrame();

		// Start a new frame for the GLFW platform backend.
		ImGui_ImplGlfw_NewFrame();

		// Begin a new ImGui frame.
		// All UI widgets for this frame are created after this call.
		ImGui::NewFrame();

        // Set content window size.
        ImGui::SetNextWindowSize(
            ImVec2(800.0f, 600.0f),
            ImGuiCond_FirstUseEver
        );

		// Begin a new ImGui window named "DSP Playground".
		ImGui::Begin("DSP Playground");

		audioHost.copyWaveForm(
			std::span<float, leftWaveform.size()>(
				leftWaveform.data(),
				leftWaveform.size()
			),
			std::span<float, rightWaveform.size()>(
				rightWaveform.data(),
				rightWaveform.size()
			)
		);

		// Waveform visualization.
		static float amplitudeRange = 1.0f;

		ImGui::SliderFloat(
			"Amplitude Range",
			&amplitudeRange,
			1.0f,
			5.0f
		);

		drawWaveform(
			"Left",
			leftWaveform,
			amplitudeRange
		);

		ImGui::Dummy(ImVec2(0.0f, 12.0f));

		drawWaveform(
			"Right",
			rightWaveform,
			amplitudeRange
		);

		ImGui::Dummy(ImVec2(0.0f, 12.0f));

		// Audio Configurations Setting Modal.
		if (ImGui::Button("Audio Configurations")) {
			sampleRateBeforeModal = sampleRate;
			maxBlockSizeBeforeModal = maxBlockSize;
			frameCountBeforeModal = frameCount;
			ImGui::OpenPopup("SetAudioConfigs");
		}
		setAudioConfigsModal();

		// Align the cancle button to the right
		ImGui::SameLine();

		importMusicScore();

		if (isImportJsonScore) {
			displayParts();
		}

		if (
			!isSetInstruments.empty()
			&&
			std::ranges::find(isSetInstruments, false)
			==
			std::end(isSetInstruments)
		) {
			longestReleaseSeconds = 0.0;
			for (const auto& instSettings : instSettingsVec) {
				double currReleaseSeconds =
					instSettings->adsrSettings.releaseSeconds;
				longestReleaseSeconds = std::max(
					longestReleaseSeconds,
					currReleaseSeconds
				);
			}
			renderSeconds =
				scoreSeconds + longestReleaseSeconds;
			isSetRenderSeconds = true;
		}

		std::size_t i;
		if (
			isImportJsonScore &&
			!partIds.empty() &&
			partIds.size() == instSettingsVec.size() &&
			partIds.size() == isSetInstruments.size()
		) {
			int normIdx = static_cast<int>(
				instSettingsVec.front()->oscSettings.normType
			);

			ImGui::BeginDisabled(isPlaying || isPausing);

			if (ImGui::Combo(
				"Select Normalization Type",
				&normIdx,
				normTypeArr,
				IM_ARRAYSIZE(normTypeArr)
			)) {
				const auto normType =
					static_cast<dsp_core::NormType>(normIdx);

				for (i = 0; i < partIds.size(); ++i) {
					auto& settings = *instSettingsVec[i];

					settings.oscSettings.normType = normType;

					if (isSetInstruments[i]) {
						engine.setInstrument(
							partIds[i], settings
						);
					}
				}
			}

			ImGui::EndDisabled();
		}

        // Play Audio.
		ImGui::BeginDisabled(
			!isSetRenderSeconds
		);
		if (ImGui::Button("Play") && !isPlaying) {
			isPlaying = true;
			isPausing = false;
			audioHost.play();
		};
		ImGui::EndDisabled();

		// Align the cancle button to the right
		ImGui::SameLine();

		// Pause Audio.
		ImGui::BeginDisabled(
			!isSetRenderSeconds
			||
			!isPlaying
		);
        if (ImGui::Button("Pause")) {
			isPlaying = false;
			isPausing = true;
			audioHost.pause();
		};
		ImGui::EndDisabled();

		// Align the cancle button to the right
		ImGui::SameLine();

        // Stop Audio.
		ImGui::BeginDisabled(
			!isSetRenderSeconds
			||
			!isPlaying
			&&
			!isPausing
		);
        if (ImGui::Button("Stop")) {
			isPlaying = false;
			isPausing = false;
			audioHost.stop();
			audioHost.resetOutputUnderflowCount();
		}
		ImGui::EndDisabled();

		ImGui::Text(
			"Output Underflow Count: %llu",
			static_cast<unsigned long long>(
				audioHost.getOutputUnderflowCount()
			)
		);

		ImGui::Separator();

		ImGui::BeginDisabled(
			!isSetRenderSeconds
			&&
			(
			isPlaying == true
			||
			isPausing == true
			)
		);

		ImGui::EndDisabled();

        // Manipulate Master Gain.
		if (ImGui::SliderFloat(
			"Master Gain", &masterGain, 0.0f, 1.0f
		)) {
			engine.setMasterGain(masterGain);
		}

		ImGui::Separator();

        // Export to WAV file.
		if (ImGui::Button("Export to Wav File")) {
			engine.rewind();
			wavRenderer.renderWavFile(
				engine,
				wavPath(),
				std::ceil(
					renderSeconds * sampleRate
				)
			);
		}

		updateBenchmarkProcess();

		ImGui::SeparatorText("Audio Engine Benchmark");

		bool disableBenchmarkButton =
			isPlaying || isPausing || isBenchmarkRunning;
#ifndef BENCHMARK_EXECUTABLE_PATH
		disableBenchmarkButton = true;
#endif

		ImGui::BeginDisabled(disableBenchmarkButton);
		if (ImGui::Button("Run Benchmark")) {
			benchmarkResults.clear();
			benchmarkError.clear();
			isBenchmarkRunning = true;
			benchmarkFuture = std::async(
				std::launch::async,
				runBenchmarkProcess
			);
		}
		ImGui::EndDisabled();

		if (isBenchmarkRunning) {
			ImGui::SameLine();
			ImGui::TextUnformatted("Benchmark running...");
		}

#ifndef BENCHMARK_EXECUTABLE_PATH
		ImGui::TextDisabled(
			"Benchmark support is disabled in this build."
		);
#endif

		if (!benchmarkError.empty()) {
			ImGui::TextColored(
				ImVec4(1.0f, 0.3f, 0.3f, 1.0f),
				"%s",
				benchmarkError.c_str()
			);
		}

		if (
			!benchmarkResults.empty()
			&&
			ImGui::BeginTable(
				"BenchmarkResults",
				6,
				ImGuiTableFlags_Borders |
				ImGuiTableFlags_RowBg
			)
		) {
			ImGui::TableSetupColumn("Benchmark");
			ImGui::TableSetupColumn("Real Time");
			ImGui::TableSetupColumn("CPU Time");
			ImGui::TableSetupColumn("Deadline");
			ImGui::TableSetupColumn("Usage");
			ImGui::TableSetupColumn("Unit");
			ImGui::TableHeadersRow();

			for (const BenchmarkResult& result : benchmarkResults) {
				const bool canCalculateUsage =
					result.deadlineUs > 0.0
					&&
					result.timeUnit == "us";
				
				const double usagePercent = canCalculateUsage
					? (result.cpuTime / result.deadlineUs) * 100.0
					: 0.0;

				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				ImGui::TextUnformatted(result.name.c_str());

				ImGui::TableSetColumnIndex(1);
				ImGui::Text("%.3f", result.realTime);

				ImGui::TableSetColumnIndex(2);
				ImGui::Text("%.3f", result.cpuTime);

				ImGui::TableSetColumnIndex(3);
				ImGui::Text("%.3f", result.deadlineUs);

				ImGui::TableSetColumnIndex(4);
				if (canCalculateUsage) {
					ImGui::Text("%.2f", usagePercent);
				} else {
					ImGui::TextUnformatted("N/A");
				}

				ImGui::TableSetColumnIndex(5);
				ImGui::TextUnformatted(result.timeUnit.c_str());
			}

			ImGui::EndTable();
		}

		// Finish building the ImGui window.
		ImGui::End();

		// Generate the final draw data for all ImGui widgets.
		ImGui::Render();

		// Get the current framebuffer size.
		// This may differ from the window size on HiDPI displays.
		int width;
		int height;

		glfwGetFramebufferSize(
			window, &width, &height
		);

		// Set the OpenGL viewport to cover the entire framebuffer.
		glViewport(
			0, 0, width, height
		);

		// Clear the screen using the current clear color.
		glClear(GL_COLOR_BUFFER_BIT);

		// Render all ImGui draw commands using OpenGL.
		ImGui_ImplOpenGL3_RenderDrawData(
			ImGui::GetDrawData()
		);

		// Present the rendered frame to the screen.
		// This swaps the back buffer and front buffer.
		glfwSwapBuffers(window);
	}

}  // openGUIApplication

void setAudioConfigsModal()
{
	// Center Modal
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(
		center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f)
	);

	// Input Configurations
	if (ImGui::BeginPopupModal(
		"SetAudioConfigs", NULL, ImGuiWindowFlags_AlwaysAutoResize
	)) {
		if (ImGui::InputScalar(
			"Sample Rate", ImGuiDataType_Double, &sampleRate
		)) {
			sampleRate = std::max(1.0, sampleRate);
		}
		const std::uint32_t one = 1;
		if (ImGui::InputScalar(
			"Max Block Size", ImGuiDataType_U32, &maxBlockSize
		)) {
			maxBlockSize = std::max(one, maxBlockSize);
		}
		if (ImGui::InputScalar(
			"Frame Count", ImGuiDataType_U32, &frameCount
		)) {
			frameCount = std::max(one, frameCount);
		}

		if (ImGui::Button("Save", ImVec2(120, 0))) {
			isSetAudioConfigs = true;
			engine.reset();
			isImportJsonScore = false;
			ImGui::CloseCurrentPopup();
		}

		// Align the cancle button to the right
		ImGui::SameLine();
		if (ImGui::Button("Cancle", ImVec2(120, 0))
		) {
			sampleRate = sampleRateBeforeModal;
			maxBlockSize = maxBlockSizeBeforeModal;
			frameCount = frameCountBeforeModal;
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}
}  // setAudioConfigsModal

void importMusicScore()
{
	// Center Modal
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(
		center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f)
	);

	ImGui::BeginDisabled(!isSetAudioConfigs);

	const bool shouldOpen = ImGui::Button("Import JSON Score");

	ImGui::EndDisabled();

	if (shouldOpen) {
        IGFD::FileDialogConfig config;

        config.path =
			(configDir / "json-music-scores").string();

		// Allow to select only one file.
        config.countSelectionMax = 1;

		// Prevent interaction with other ImGui windows while the dialog is open.
        config.flags = ImGuiFileDialogFlags_Modal;

		// Open a file dialog that only shows JSON files.
        ImGuiFileDialog::Instance()->OpenDialog(
            "SelectScoreFile",
            "Select JSON Score",
            ".json",
            config
        );
    }
    // Draw and process the file dialog every frame.
    if (
        ImGuiFileDialog::Instance()->Display(
            "SelectScoreFile"
        )
    ) {
        // Store the selected file path when the user confirms.
        if (ImGuiFileDialog::Instance()->IsOk()) {
            jsonScorePath =
                ImGuiFileDialog::Instance()->GetFilePathName();

			audioHost.prepare(
				engine,
				sampleRate,
				maxBlockSize,
				masterGain,
				runPlaybackCompiler(
					jsonScorePath, sampleRate
				),
				static_cast<unsigned long>(
					frameCount
				)
			);

			playback_runtime::PlaybackRuntime& runtime =
				engine.getRuntime();

			using PlaybackEvent =
				playback_runtime::PlaybackEvent;

			std::span<const PlaybackEvent> events =
				runtime.getEvents();

			std::uint32_t lastEventFrame = 0;
			std::set<std::uint16_t> usedPartIds;

			for (const PlaybackEvent& event : events) {
				usedPartIds.insert(event.partId);
				lastEventFrame = std::max(
					lastEventFrame,
					event.samplePosition
				);
			}

			partIds.assign(
				usedPartIds.begin(),
				usedPartIds.end()
			);

			scoreSeconds =
				static_cast<double>(lastEventFrame)
				/
				sampleRate;

			isImportJsonScore = true;
        }
        // Close the dialog after confirmation or cancellation.
        ImGuiFileDialog::Instance()->Close();
    }
}  // importMusicScore

void displayParts()
{
	if (instSettingsVec.size() == 0) {
		for (const std::uint16_t partId : partIds) {
			instSettingsVec.push_back(
				new dsp_core::InstSettings{
					.id = std::to_string(partId),
					.numVoices{1},
					.oscSettings{
						.waveType{
							dsp_core::WaveType::Sine
						}
					},
					.adsrSettings{
						.attack{
							.seconds{1.25},
							.targetGain{1.0f}
						},
						.decay{
							.seconds{1.25},
							.targetGain{0.7f}
						},
						.sustainSeconds{1.25},
						.releaseSeconds{1.25},
						.curve{
							dsp_core::EnvelopeCurve::Linear
						}
					},
					.pan{},
					.level{1.0f}
				}
			);
		}
		isSetInstruments.resize(partIds.size());
	}

	std::size_t i;
	for (i = 0; i < partIds.size(); i++) {
		// Push a unique ID onto the stack to prevent widget ID collisions in loops.
		ImGui::PushID(static_cast<int>(i));

		auto instSettings = instSettingsVec[i];

		ImGui::Text("Part %s", instSettings->id.c_str());

// AdsrSettings Start
		drawAdsrEditor(instSettings->adsrSettings);

		ImGui::BeginGroup();

		ImGui::BeginDisabled(
			instSettings->adsrSettings.curve
			==
			static_cast<dsp_core::EnvelopeCurve>(1)
		);

		if (ImGui::Button("Set Linear")) {
			instSettings->adsrSettings.curve =
				static_cast<dsp_core::EnvelopeCurve>(0);
		}

		ImGui::EndDisabled();

		ImGui::SameLine();

		ImGui::BeginDisabled(
			instSettings->adsrSettings.curve
			==
			static_cast<dsp_core::EnvelopeCurve>(0)
		);

		if (ImGui::Button("Set Exponential")) {
			instSettings->adsrSettings.curve =
				static_cast<dsp_core::EnvelopeCurve>(1);
		}

		ImGui::EndDisabled();

		ImGui::Text("A(seconds)");
		if (ImGui::InputScalar(
			"A(seconds)", ImGuiDataType_Double,
			&instSettings->adsrSettings.attack.seconds
		)) {
			instSettings->adsrSettings.attack.seconds =
				std::max(
					instSettings->adsrSettings.attack.seconds,
					0.0
				);
		}

		ImGui::Text("A(target gain)");
		if (ImGui::InputScalar(
			"A(target gain)", ImGuiDataType_Float,
			&instSettings->adsrSettings.attack.targetGain
		)) {
			instSettings->adsrSettings.attack.targetGain =
				std::max(
					instSettings->adsrSettings.attack.targetGain,
					0.0f
				);
		}

		ImGui::Text("D(seconds)");
		if (ImGui::InputScalar(
			"D(seconds)", ImGuiDataType_Double,
			&instSettings->adsrSettings.decay.seconds
		)) {
			instSettings->adsrSettings.decay.seconds =
				std::max(
					instSettings->adsrSettings.decay.seconds,
					0.0
				);
		}

		ImGui::Text("D(target gain)");
		if (ImGui::InputScalar(
			"d(target gain)", ImGuiDataType_Float,
			&instSettings->adsrSettings.decay.targetGain
		)) {
			instSettings->adsrSettings.decay.targetGain =
				std::max(
					instSettings->adsrSettings.decay.targetGain,
					0.0f
				);
		}

		ImGui::Text("S(seconds)");
		if (ImGui::InputScalar(
			"S(seconds)", ImGuiDataType_Double,
			&instSettings->adsrSettings.sustainSeconds
		)) {
			instSettings->adsrSettings.sustainSeconds =
				std::max(
					instSettings->adsrSettings.sustainSeconds,
					0.0
				);
		}

		ImGui::Text("R(seconds)");
		if (ImGui::InputScalar(
			"R(seconds)", ImGuiDataType_Double,
			&instSettings->adsrSettings.releaseSeconds
		)) {
			instSettings->adsrSettings.releaseSeconds =
				std::max(
					instSettings->adsrSettings.releaseSeconds,
					0.0
				);
		}

		ImGui::EndGroup();
// AdsrSettings End

		std::size_t one = 1;
		if (sizeof(std::size_t) == 4) {
			if (ImGui::InputScalar(
				"Number of Voices",
				ImGuiDataType_U32,
				&instSettings->numVoices
			)) {
				instSettings->numVoices =
					std::max(one, instSettings->numVoices);
			}
		}
		else if (sizeof(std::size_t) == 8) {
			if (ImGui::InputScalar(
				"Number of Voices",
				ImGuiDataType_U64,
				&instSettings->numVoices
			)) {
				instSettings->numVoices =
					std::max(one, instSettings->numVoices);
			}
		}
		else {
			std::runtime_error(
				"sizeof(std::size_t) = "
				+
				std::to_string(sizeof(std::size_t))
			);
		}

		if (ImGui::SliderFloat(
			"Level", &instSettings->level, 0.0f, 1.0f
		)) {
			instSettings->level = std::max(0.0f, instSettings->level);
			instSettings->level = std::min(1.0f, instSettings->level);
			engine.updateInstGain(
				partIds[i], instSettings->level
			);
		}

// OscSettings Start
		ImGui::BeginGroup();

		const auto waveName = [](
			const std::size_t i
		) -> std::string {
			switch (i) {
				case 0:
					return "Sine";
				case 1:
					return "Triangle";
				case 2:
					return "Square";
				case 3:
					return "Sawtooth";
				default:
					throw std::runtime_error(
						"i = "
						+
						std::to_string(i)
					);
			}
		};

		for (std::size_t i = 0; i < 4; i++) {
			dsp_core::WaveType wave =
				static_cast<dsp_core::WaveType>(i);

			std::string waveBtnName =
				"Set " + waveName(i) + " Wave";

			ImGui::BeginDisabled(
				instSettings->oscSettings.waveType
				==
				wave
			);
			if (ImGui::Button(waveBtnName.data())) {
				instSettings->oscSettings.waveType = wave;
			}
			ImGui::EndDisabled();
			if (i < 3) ImGui::SameLine();
		}

		ImGui::InputScalar(
			"Number of Harmonics",
			ImGuiDataType_U8,
			&instSettings->oscSettings.numHarmonics
		);

		// kMaxHarmsNum
		if (
			64 <
			instSettings->oscSettings.numHarmonics
		) {
			instSettings->oscSettings.numHarmonics =
				64;
		}

		std::string aliasingBtnName =
			(instSettings->oscSettings.allowAliasing)
			?
			"Allow Aliasing"
			:
			"Disallow Aliasing";

		if (ImGui::Button(aliasingBtnName.data())) {
			instSettings->oscSettings.allowAliasing =
				!instSettings->oscSettings.allowAliasing;
		}

		ImGui::EndGroup();

		ImGui::Separator();

		if (ImGui::Button("Set Instrument")) {
			engine.setInstrument(
				partIds[i], *instSettings
			);
			isSetInstruments[i] = true;
		}

		ImGui::Separator();
// OscSettings End/

		// Pop the ID from the stack to restore the previous ID scope.
		ImGui::PopID();
	}
}  // displayParts

void drawAdsrEditor(dsp_core::AdsrSettings& adsrSettings)
{
	dsp_core::EnvelopeStage adsrStage =
		dsp_core::EnvelopeStage::Idle;

	const auto iAdsrStage = [&]() {
		return static_cast<int>(adsrStage);
	};

	const auto szAdsrStage = [&]() {
		return static_cast<std::size_t>(adsrStage);
	};

	constexpr double idleSeconds = 0.0;

	const std::array<double, 5> seconds = {
		idleSeconds,
		adsrSettings.attack.seconds,
		adsrSettings.decay.seconds,
		adsrSettings.sustainSeconds,
		adsrSettings.releaseSeconds
	};

	std::array<double*, 5> secondsPtrs = {
		nullptr,
		&adsrSettings.attack.seconds,
		&adsrSettings.decay.seconds,
		&adsrSettings.sustainSeconds,
		&adsrSettings.releaseSeconds
	};

	std::array<float*, 5> targetGainsPtrs = {
		nullptr,
		&adsrSettings.attack.targetGain,
		&adsrSettings.decay.targetGain,
		nullptr,
		nullptr
	};

	const auto elapsedSeconds = [&](
		std::size_t i
	) {
		i--;
		double res = idleSeconds;
		for (i; 0 < i; i--) res += seconds[i];
		return res;
	};

	const auto processingSeconds = [&](
		std::size_t i
	) {
		return seconds[i];
	};

	const auto remainingSeconds = [&](
		std::size_t i
	) {
		i++;
		double res = 0.0;
		for (i; i < 5; i++) res += seconds[i];
		return res;
	};

	/**
     * Define the visible size of the ADSR editor.
     *
     * `canvasPosition` is expressed in absolute screen coordinates,
     * not coordinates relative to the current ImGui window.
     * All envelope points must therefore be offset by this position.
     */
    const ImVec2 canvasSize{500.0f, 200.0f};
    const ImVec2 canvasPosition = ImGui::GetCursorScreenPos();

	/**
     * Reserve an area in the ImGui layout without drawing a visible widget.
     *
     * The invisible button allows ImGui to detect whether this canvas is:
     * - hovered by the mouse,
     * - clicked,
     * - currently being dragged.
     *
     * "##AdsrEditor" creates an internal ImGui ID while hiding the label.
     */
    ImGui::InvisibleButton("##AdsrEditor", canvasSize);

	/**
     * Obtain the draw list associated with the current ImGui window.
     *
     * The draw list is used for low-level drawing operations such as
     * drawing the border, envelope lines, and circular control handles.
     */
    ImDrawList* drawList = ImGui::GetWindowDrawList();

	/**
     * Convert an ADSR time and gain into an ImGui screen position.
     *
     * Time conversion:
     *     0 seconds           -> left edge
     *     viewSeconds seconds -> right edge
     *
     * Gain conversion:
     *     gain 1.0 -> top edge
     *     gain 0.0 -> bottom edge
     *
     * The Y value must be inverted because screen coordinates increase
     * downwards, while an envelope gain normally increases upwards.
     */
    const auto toPoint = [&](const double seconds, const float gain)
	{
		return ImVec2{
			canvasPosition.x
			+
			static_cast<float>(seconds / viewSeconds)
			*
			canvasSize.x,

			// Invert Y-axis because ImGui screen coordinates increase downwards
			canvasPosition.y
			+
			(1.0f - gain) * canvasSize.y
		};
	};

	/**
     * Build the five points that form the ADSR envelope.
     *
     * The values stored in `AdsrSettings` are stage durations, not absolute
     * positions. Therefore, the X position of each point must be calculated
     * by accumulating all previous stage durations.
     *
     * Point 0: envelope origin (Idle)
     * Point 1: end of Attack
     * Point 2: end of Decay
     * Point 3: end of Sustain
     * Point 4: end of Release
     */
    const auto createPoints = [&]() {
		std::vector<ImVec2> result;
		result.resize(5);
		result[0] = toPoint(0.0, 0.0f);
		for (std::size_t i = 1; i < 5; i++) {
			float targetGains = 0.0f;
			if (i == 1) {
				targetGains =
					adsrSettings.attack.targetGain;
			}
			else if (i == 2 || i == 3) {
				targetGains =
					adsrSettings.decay.targetGain;
			}
			result[i] = toPoint(
				 elapsedSeconds(i)
				 +
				 processingSeconds(i),
				 targetGains
			);
		}
		return result;
	};

	std::vector<ImVec2> points = createPoints();

	/**
     * ImGui rebuilds this function every frame, so an ordinary local
     * variable cannot remember which handle is currently being dragged.
     *
     * ImGuiStorage keeps the active handle index between frames.
     * Because `displayParts()` uses `ImGui::PushID()`, each instrument part
     * receives an independent ADSR editor state.
     *
     * A value of -1 means that no handle is selected.
     */
    ImGuiStorage* storage = ImGui::GetStateStorage();

	/**
     * `canvasHovered` is true while the mouse cursor is inside the canvas.
     *
     * `canvasActive` remains true after the user presses the mouse button
     * on the canvas and continues to hold it. This allows a handle to keep
     * moving even if the cursor temporarily leaves the canvas.
     */
	const bool canvasHovered = ImGui::IsItemHovered();
    const bool canvasActive = ImGui::IsItemActive();

	/**
     * Define the visible radius of each draggable handle in pixels.
     *
     * A slightly larger radius may be used for mouse hit testing
     * so that the user does not have to click the exact center.
     */
    constexpr float handleRadius = 6.0f;

	/**
     * Convert the current mouse X coordinate back into seconds.
     *
     * First, the mouse position is converted into a normalized value
     * between 0.0 and 1.0. The normalized value is then multiplied by
     * `viewSeconds`.
     *
     * `std::clamp` prevents a dragged handle from producing a negative
     * time or a time greater than the visible time range.
     */
    const auto mouseToSeconds = [&](const ImVec2 mousePosition)
	{
        const float normalizedX = std::clamp(
            (mousePosition.x - canvasPosition.x) / canvasSize.x,
            0.0f,
            1.0f
        );
        return static_cast<double>(normalizedX) * viewSeconds;
    };

	/**
     * Convert the current mouse Y coordinate back into a normalized gain.
     *
     * The subtraction from 1.0 reverses the screen Y direction:
     *     canvas top    -> gain 1.0
     *     canvas bottom -> gain 0.0
     */
    const auto mouseToGain = [&](const ImVec2 mousePosition)
	{
        return std::clamp(
			1.0f - (mousePosition.y - canvasPosition.y) / canvasSize.y,
            0.0f,
            1.0f
        );
    };

	const ImGuiID adsrStageId = ImGui::GetID("##AdsrStage");

	adsrStage = static_cast<dsp_core::EnvelopeStage>(
		storage->GetInt(adsrStageId)
	);

	/**
     * When the user clicks the canvas, find the nearest control handle.
     *
     * Point zero is not checked because the envelope origin is fixed.
     * The squared distance is used instead of the real distance because
     * comparing squared values avoids an unnecessary square-root operation.
     */
	if
	(
		canvasHovered
		&&
		ImGui::IsMouseClicked(ImGuiMouseButton_Left)
	) {
		const ImVec2 mousePosition = ImGui::GetMousePos();

		// Make the clickable area slightly larger than the visible circle.
		const float hitRadius = handleRadius + 4.0f;

		float nearestDistanceSquared = hitRadius * hitRadius;

		adsrStage = dsp_core::EnvelopeStage::Idle;
		for (std::size_t i = 1; i < 5; i++) {
			const ImVec2& handlePosition = points[i];
			const float deltaX =
				mousePosition.x - handlePosition.x;
			const float deltaY =
				mousePosition.y - handlePosition.y;
			const float distanceSquared =
				deltaX * deltaX
				+
				deltaY * deltaY;

			if (distanceSquared <= nearestDistanceSquared) {
				nearestDistanceSquared = distanceSquared;
				adsrStage =
					static_cast<dsp_core::EnvelopeStage>(i);
			}
		}
		// Preserve the selected handle for the following ImGui frames.
		storage->SetInt(adsrStageId, iAdsrStage());
	}

	/**
     * Update the ADSR settings while the selected handle is being dragged.
     *
     * The mouse position is first converted from screen coordinates into
     * envelope time and gain values. Each handle modifies a different part
     * of `AdsrSettings`.
     */
	if
	(
		canvasActive
		&&
		0 < iAdsrStage() && iAdsrStage() < 5
		&&
		ImGui::IsMouseDown(ImGuiMouseButton_Left)
	) {
		const ImVec2 mousePosition = ImGui::GetMousePos();
		const double mouseSeconds = mouseToSeconds(mousePosition);
		const float mouseGain = mouseToGain(mousePosition);

		const double onCanvasElapsedSeconds =
			elapsedSeconds(szAdsrStage());

		const auto onCanvasRemainingSeconds = [&]() {
			double res = std::max(
				onCanvasElapsedSeconds,
				viewSeconds
				-
				remainingSeconds(szAdsrStage())
			);
			res = std::clamp(
				mouseSeconds,
				onCanvasElapsedSeconds,
				res
			);
			return res - onCanvasElapsedSeconds;
		};

		std::size_t j = szAdsrStage();
		if (0 < j && j < 5) {
			if (secondsPtrs[j] != nullptr) {
				*secondsPtrs[j] =
					onCanvasRemainingSeconds();
			}
			if (targetGainsPtrs[j] != nullptr) {
				*targetGainsPtrs[j] =
					mouseGain;
			}
		}

        /**
         * Rebuild the points immediately after changing the settings.
         * This makes the envelope line follow the mouse in the same frame.
         */
        points = createPoints();
	}

    /**
     * From Release to Idle.
     */
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {

		adsrStage = dsp_core::EnvelopeStage::Idle;
		storage->SetInt(adsrStageId, iAdsrStage());
    }

    /**
	 * Draw the visible boundary of the ADSR editor.
	 */
    drawList->AddRect(
        canvasPosition,
        {
            canvasPosition.x + canvasSize.x,
            canvasPosition.y + canvasSize.y
        },
        IM_COL32(120, 120, 120, 255)
    );

    /**
     * Connect all ADSR points with one open polyline.
     *
     * The line is not closed because the final Release point should not
     * connect back to the initial Attack origin.
     */
    drawList->AddPolyline(
        points.data(),
        static_cast<int>(points.size()),
        IM_COL32(80, 200, 255, 255),
        ImDrawFlags_None,
        2.0f
    );

	/**
     * Draw one circular control handle for each editable stage endpoint.
     */
    for (std::size_t i = 1; i < points.size(); i++) {
		const bool isSelectedStage = (i == szAdsrStage());
        drawList->AddCircleFilled(
            points[i],
            handleRadius,
			// True when this handle is the one currently being dragged.
            isSelectedStage
                ? IM_COL32(255, 180, 60, 255)	// Orange
                : IM_COL32(230, 230, 230, 255)	// Gray
        );
    }

	ImGui::SameLine();

}  // drawAdsrEditor

void drawWaveform(
    const char* label,
    std::span<const float> samples,
    float amplitudeRange
)
{
    if (samples.size() < 2) {
        return;
    }

    ImGui::PushID(label);
    ImGui::TextUnformatted(label);

    constexpr float kHeight = 120.0f;
    constexpr float kLabelWidth = 45.0f;

    const ImVec2 origin = ImGui::GetCursorScreenPos();

    const float width = std::max(
        1.0f,
        ImGui::GetContentRegionAvail().x - kLabelWidth
    );

    const ImVec2 plotMin{
        origin.x + kLabelWidth,
        origin.y
    };

    const ImVec2 plotMax{
        plotMin.x + width,
        plotMin.y + kHeight
    };

    ImGui::Dummy(
        ImVec2(width + kLabelWidth, kHeight)
    );

    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const auto amplitudeToY = [&](float amplitude) {
        return plotMin.y
            + (amplitudeRange - amplitude)
            / (2.0f * amplitudeRange)
            * kHeight;
    };

    // Draw the graph boundary.
    drawList->AddRect(
        plotMin,
        plotMax,
        IM_COL32(120, 120, 120, 255)
    );

    // Draw Y-axis ticks and horizontal grid lines.
    for (int i = 0; i <= 4; ++i) {
        const float amplitude =
            amplitudeRange * (1.0f - i * 0.5f);

        const float y = amplitudeToY(amplitude);

        const std::string tick =
            std::to_string(amplitude).substr(0, 4);

        drawList->AddText(
            ImVec2(origin.x, y - 7.0f),
            IM_COL32(200, 200, 200, 255),
            tick.c_str()
        );

        drawList->AddLine(
            ImVec2(plotMin.x, y),
            ImVec2(plotMax.x, y),
            IM_COL32(100, 100, 100, 100)
        );
    }

    // Clip drawing to the graph area.
    drawList->PushClipRect(plotMin, plotMax, true);

    // Draw the output limits.
    for (float limit : {-1.0f, 1.0f}) {
        const float y = amplitudeToY(limit);

        drawList->AddLine(
            ImVec2(plotMin.x, y),
            ImVec2(plotMax.x, y),
            IM_COL32(255, 80, 80, 255)
        );
    }

    // Draw waveform.
    for (std::size_t i = 1; i < samples.size(); ++i) {
        const float x0 = plotMin.x
            + width * static_cast<float>(i - 1)
            / static_cast<float>(samples.size() - 1);

        const float x1 = plotMin.x
            + width * static_cast<float>(i)
            / static_cast<float>(samples.size() - 1);

        drawList->AddLine(
            ImVec2(x0, amplitudeToY(samples[i - 1])),
            ImVec2(x1, amplitudeToY(samples[i])),
            IM_COL32(80, 200, 255, 255)
        );
    }

    drawList->PopClipRect();

    ImGui::PopID();
}
