# video-concat

`video-concat` combines two videos by adding the pixel values of corresponding frames. Both clips appear at the same time, and encoding stops when either clip runs out of frames. The output contains video only.

## Build

You’ll need CMake 3.20 or newer, a C++20 compiler, OpenCV with the `core`, `imgproc`, and `videoio` modules, and MXWrite. Both libraries need to be discoverable by CMake.

```sh
cmake -S . -B build
cmake --build build --config Release
```

If CMake can’t find a library, set `OpenCV_DIR` or `MXWrite_DIR` to the directory containing the corresponding CMake package configuration file.

## Usage

```sh
./build/opencv_concat first.avi second.avi combined.mp4
```

With a multi-config generator such as Visual Studio, the executable is under `build/Release`.

Supported input formats depend on the codecs available to your OpenCV video backend.

The first video sets the output frame size and frame rate. The tool resizes the second video to match and pads odd dimensions by one pixel. If the first video’s frame rate is unavailable, the output uses 30 fps. Frames are paired by position, so clips with different frame rates can drift out of sync.

The tool reports progress in the terminal. Press Ctrl+C to stop early and finalize the output written so far. Use an output path different from either input.

## Credits

Jared Bruni used OpenAI Codex to help with this project.

## License

Released under the [MIT License](LICENSE).
