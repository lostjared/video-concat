#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

#include <mxwrite.hpp>
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/videoio.hpp>

namespace {

volatile std::sig_atomic_t interrupted = 0;
constexpr int interruptedExitCode = 130;

void handleInterrupt(int) { interrupted = 1; }

void showProgress(std::int64_t frames, double totalFrames) {
  std::cerr << "\rProcessed " << frames << " frames";
  if (totalFrames > 0.0) {
    const int percent =
        static_cast<int>(std::min(100.0, 100.0 * frames / totalFrames));
    std::cerr << " (" << percent << "%)";
  }
}

bool encodeVideo(const std::string &input1, const std::string &input2,
                 const std::string &output) {
  cv::VideoCapture capture1(input1);
  if (!capture1.isOpened()) {
    std::cerr << "Could not open input video: " << input1 << '\n';
    return false;
  }

  cv::VideoCapture capture2(input2);
  if (!capture2.isOpened()) {
    std::cerr << "Could not open input video: " << input2 << '\n';
    return false;
  }

  namespace fs = std::filesystem;
  if (fs::exists(output) &&
      (fs::equivalent(output, input1) || fs::equivalent(output, input2))) {
    std::cerr << "Choose an output path different from either input video.\n";
    return false;
  }

  cv::Mat frame1, frame2;
  if (!capture1.read(frame1) || !capture2.read(frame2)) {
    std::cerr
        << "Both input videos must contain at least one readable frame.\n";
    return false;
  }

  if (interrupted) {
    return true;
  }

  const cv::Size size = frame1.size();
  const int padRight = size.width % 2;
  const int padBottom = size.height % 2;
  double fps = capture1.get(cv::CAP_PROP_FPS);
  if (!std::isfinite(fps) || fps <= 0.0) {
    fps = 30.0;
  }
  const double frames1 = capture1.get(cv::CAP_PROP_FRAME_COUNT);
  const double frames2 = capture2.get(cv::CAP_PROP_FRAME_COUNT);
  const double totalFrames = std::isfinite(frames1) && std::isfinite(frames2)
                                 ? std::min(frames1, frames2)
                                 : 0.0;

  EncodeOptions options;
  options.codec = "software";
  options.block_when_full = true;

  Writer writer;
  if (!writer.open(output, size.width + padRight, size.height + padBottom,
                   static_cast<float>(fps), options)) {
    std::cerr << "Could not open output video: " << output << '\n';
    return false;
  }

  using Clock = std::chrono::steady_clock;
  constexpr auto progressInterval = std::chrono::milliseconds(250);
  auto nextProgress = Clock::now() + progressInterval;
  showProgress(0, totalFrames);

  cv::Mat combined, padded, rgba;
  do {
    if (interrupted) {
      break;
    }

    if (frame1.size() != size) {
      cv::resize(frame1, frame1, size);
    }
    if (frame2.size() != size) {
      cv::resize(frame2, frame2, size);
    }
    cv::add(frame1, frame2, combined);
    if (padRight || padBottom) {
      cv::copyMakeBorder(combined, padded, 0, padBottom, 0, padRight,
                         cv::BORDER_CONSTANT);
    }
    cv::cvtColor(padRight || padBottom ? padded : combined, rgba,
                 cv::COLOR_BGR2RGBA);
    if (interrupted) {
      break;
    }
    writer.write(rgba.data);
    const auto now = Clock::now();
    if (now >= nextProgress) {
      showProgress(writer.get_frame_count(), totalFrames);
      nextProgress = now + progressInterval;
    }
  } while (!interrupted && capture1.read(frame1) && !interrupted &&
           capture2.read(frame2));

  const auto frames = writer.get_frame_count();
  writer.close();
  showProgress(frames, totalFrames);
  std::cerr << (interrupted ? " — interrupted\n" : " — complete\n");
  if (frames > 0) {
    std::cerr << "Saved " << output << '\n';
  }
  return true;
}

} // namespace

int main(int argc, char **argv) {
  if (argc != 4) {
    std::cerr << "Usage: " << argv[0] << " <input1> <input2> <output>\n";
    return EXIT_FAILURE;
  }
  if (std::signal(SIGINT, handleInterrupt) == SIG_ERR) {
    std::cerr << "Could not install the Ctrl+C handler.\n";
    return EXIT_FAILURE;
  }

  try {
    const bool success = encodeVideo(argv[1], argv[2], argv[3]);
    if (interrupted) {
      return interruptedExitCode;
    }
    return success ? EXIT_SUCCESS : EXIT_FAILURE;
  } catch (const std::exception &error) {
    std::cerr << "Video processing failed: " << error.what() << '\n';
    return EXIT_FAILURE;
  }
}
