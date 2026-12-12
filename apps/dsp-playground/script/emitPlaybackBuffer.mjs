import {
    readFile
} from "node:fs/promises";
import {
    compileScoreToBuffer
} from "../../../packages/playback-compiler/dist/index.js";

const jsonScorePath = process.argv[2];
const sampleRate = Number(process.argv[3]);

if (!jsonScorePath) {
    throw new Error("Invalid JSON score path");
}

if (sampleRate <= 0) {
    throw new Error("Invalid sample rate");
}

const score = JSON.parse(
    await readFile(jsonScorePath, "utf8")
);

const buffer = compileScoreToBuffer(
    score,
    sampleRate
);

process.stdout.write(
    Buffer.from(
        buffer.buffer,
        buffer.byteOffset,
        buffer.byteLength
    )
);
