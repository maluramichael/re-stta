#include "app/recorder.h"
#include "platform/platform.h"
#include "platform/process.h"
#include "test.h"

#include <cstdint>
#include <string>
#include <vector>

TEST("app: the recorder writes one picture per owed tick into one video") {
    const std::string dir = test::temp_dir("recorder");
    restta::platform::ChildPipe probe;
    if (!probe.start({"ffmpeg", "-version"}, dir + "ffmpeg.txt") || probe.finish() != 0) SKIP("ffmpeg not in PATH");
    const std::string path = dir + "run.mp4";
    restta::platform::remove_file(path);

    restta::app::Recorder recorder(path, 30);
    const std::vector<uint8_t> picture(static_cast<size_t>(64) * 48 * 3, 128);
    CHECK(recorder.capture({1, 64, 48, picture, 1.0}, nullptr));
    CHECK(recorder.capture({3, 64, 48, picture, 1.0}, nullptr));  // tick 2 was skipped: repeated
    CHECK(!recorder.due(4, 2.0));                                 // half a picture owed at tempo 2
    CHECK(recorder.capture({5, 64, 48, picture, 2.0}, nullptr));
    CHECK_NEAR(recorder.seconds(), 4.0 / 30.0, 1e-9);

    // A window that changes its size ends the recording, what is recorded still becomes a video.
    CHECK(!recorder.capture({6, 32, 48, std::vector<uint8_t>(static_cast<size_t>(32) * 48 * 3), 1.0}, nullptr));
    CHECK(!recorder.finish());
    CHECK(restta::platform::file_exists(path));
    CHECK(!restta::platform::file_exists(path + ".video.mkv"));
    CHECK(!restta::platform::file_exists(path + ".audio.s16le"));
}
