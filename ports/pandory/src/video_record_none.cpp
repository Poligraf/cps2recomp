// SPDX-License-Identifier: GPL-3.0-only
// Recording a run as an MP4 (port/video_record.cpp: the H.264 and AAC encoders) is not on the Pandory DX: Start says so.
#include "video_record.h"

namespace port {
struct VideoRecorder::State {};
VideoRecorder::VideoRecorder() {}
VideoRecorder::~VideoRecorder() {}
bool VideoRecorder::Start(const std::string &, int, int, double, std::string &error) { error = "video recording is not on this build"; return false; }
void VideoRecorder::Picture(const uint32_t *, int, int, float, int) {}
void VideoRecorder::Sound(const int16_t *, size_t, int) {}
void VideoRecorder::Music(const float *, size_t, int) {}
bool VideoRecorder::Stop() { return true; }
void VideoRecorder::SizeFor(float shape, int lines, int &width, int &height) { height = lines; width = static_cast<int>(lines * shape + 0.5f); }
void VideoRecorder::Run() {}
void VideoRecorder::Encode(Job &) {}
void VideoRecorder::Mix(std::vector<int16_t> &, size_t) {}
bool VideoRecorder::Finish() { return true; }
} // namespace port
