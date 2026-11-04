// Must come before any standard header, otherwise MSVC does not define M_PI
#define _USE_MATH_DEFINES
#include <cmath>
#include <chrono>
#include <climits>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "fractal_ispc.h"

struct CLIOptions {
    int power = 5;
    int maxIterations = 50;
    int width = 800;
    int height = 600;
    std::string outputFile = "fractal.ppm";
    bool help = false;
    bool invalid = false;
};

struct View {
    float minX, maxX;
    float minY, maxY;
};

CLIOptions parseCLI(int argc, char** argv);
void printHelp();
void calculateRoots(int power, float *rootsRe, float *rootsIm);
void adjustViewAspect(View& view, unsigned int screenWidth, unsigned int screenHeight);
bool savePPM(const std::string& filename, const uint32_t* buffer, int width, int height);

int main(int argc, char *argv[]) {

    // CLI parsing
    CLIOptions opts = parseCLI(argc, argv);
    if (opts.invalid) {
        std::cerr << "Run with --help for usage.\n";
        return 1;
    }
    if (opts.help) {
        printHelp();
        return 0;
    }

    // Configuration
    int maxIterations = opts.maxIterations;
    unsigned int power = opts.power;
    unsigned int width = opts.width;
    unsigned int height = opts.height;

    // Math setup
    std::vector<float> rootsRe(power);
    std::vector<float> rootsIm(power);
    calculateRoots(power, rootsRe.data(), rootsIm.data());

    // View setup
    View view { -5, 5, -5, 5 };
    adjustViewAspect(view, width, height);

    std::vector<uint32_t> imageBuffer(static_cast<size_t>(width) * height);

    // Row 0 of the image is the top, so it starts at maxY and goes down
    auto start = std::chrono::steady_clock::now();
    ispc::fractal_ispc(view.minX, view.maxY, view.maxX, view.minY,
                       width, height,
                       maxIterations, power,
                       rootsRe.data(), rootsIm.data(),
                       imageBuffer.data());
    std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;
    std::cout << "Kernel time: " << elapsed.count() << " ms\n";

    return savePPM(opts.outputFile, imageBuffer.data(), width, height) ? 0 : 1;
}

CLIOptions parseCLI(int argc, char** argv) {
    CLIOptions opts;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        try {
            if ((arg == "-n" || arg == "--power") && i + 1 < argc) {
                int val = std::stoi(argv[++i]);
                if (val > 0) opts.power = val;
                else opts.invalid = true;
            }
            else if ((arg == "-i" || arg == "--max-iterations") && i + 1 < argc) {
                int val = std::stoi(argv[++i]);
                if (val > 0) opts.maxIterations = val;
                else opts.invalid = true;
            }
            else if ((arg == "-W" || arg == "--width") && i + 1 < argc) {
                int val = std::stoi(argv[++i]);
                if (val > 0) opts.width = val;
                else opts.invalid = true;
            }
            else if ((arg == "-H" || arg == "--height") && i + 1 < argc) {
                int val = std::stoi(argv[++i]);
                if (val > 0) opts.height = val;
                else opts.invalid = true;
            }
            else if ((arg == "-o" || arg == "--output") && i + 1 < argc) {
                std::string fileName = argv[++i];
                if (fileName.size() < 4 || fileName.substr(fileName.size() - 4) != ".ppm") {
                    fileName += ".ppm";
                }

                opts.outputFile = fileName;
            }
            else if (arg == "--help") {
                opts.help = true;
            }
            else {
                std::cerr << "Error: unknown option or missing value: " << arg << "\n";
                opts.invalid = true;
            }
        } catch (const std::exception&) {
            std::cerr << "Error: '" << argv[i] << "' is not a valid number for " << arg << "\n";
            opts.invalid = true;
        }
    }

    // The kernel indexes pixels with 32-bit ints
    if (static_cast<long long>(opts.width) * opts.height > INT_MAX) {
        std::cerr << "Error: image too large\n";
        opts.invalid = true;
    }

    return opts;
}

void printHelp() {
    std::cout << "Usage: fractal [options]\n"
              << "Options:\n"
              << "  -n, --power <int>           power of z (default 5)\n"
              << "  -i, --max-iterations <int>  iteration limit (default 50)\n"
              << "  -W, --width <int>           screen width (default 800)\n"
              << "  -H, --height <int>          screen height (default 600)\n"
              << "  -o, --output <filename>     output file name (default fractal.ppm)\n"
              << "  --help                      show help\n";
}

// Calculate roots of z^n - 1 function
void calculateRoots(int power, float *rootsRe, float *rootsIm) {
    for (int k = 0; k < power; ++k) {
        float angle = 2.0f * M_PI * k / power;
        rootsRe[k] = cosf(angle);
        rootsIm[k] = sinf(angle);
    }
}

// Adjust view aspect for different screen ratios
void adjustViewAspect(View& view, unsigned int screenWidth, unsigned int screenHeight) {
    float worldWidth = view.maxX - view.minX;
    float worldHeight = view.maxY - view.minY;

    float aspectScreen = (float)screenWidth / (float)screenHeight;
    float aspectWorld = worldWidth / worldHeight;

    if (aspectScreen > aspectWorld) {
        float newWidth = worldHeight * aspectScreen;
        float dx = (newWidth - worldWidth) / 2.0f;
        view.minX -= dx;
        view.maxX += dx;
    } else if (aspectScreen < aspectWorld) {
        float newHeight = worldWidth / aspectScreen;
        float dy = (newHeight - worldHeight) / 2.0f;
        view.minY -= dy;
        view.maxY += dy;
    }
}

bool savePPM(const std::string& filename, const uint32_t* buffer, int width, int height)
{
    std::ofstream f(filename, std::ios::binary);

    if (!f.is_open()) {
        std::cerr << "Error: could not open file '" << filename << "' for writing.\n";
        return false;
    }

    f << "P6\n" << width << " " << height << "\n255\n";

    // Convert 0x00RRGGBB pixels to packed RGB and write them in one call
    std::vector<unsigned char> rgb(static_cast<size_t>(width) * height * 3);
    for (size_t i = 0; i < static_cast<size_t>(width) * height; ++i) {
        uint32_t c = buffer[i];
        rgb[3 * i + 0] = static_cast<unsigned char>((c >> 16) & 0xFF);
        rgb[3 * i + 1] = static_cast<unsigned char>((c >> 8) & 0xFF);
        rgb[3 * i + 2] = static_cast<unsigned char>(c & 0xFF);
    }
    f.write(reinterpret_cast<const char*>(rgb.data()), static_cast<std::streamsize>(rgb.size()));

    if (!f) {
        std::cerr << "Error: failed writing pixel data to file '" << filename << "'.\n";
        return false;
    }

    f.close();

    if (!f) {
        std::cerr << "Error: failed closing file '" << filename << "'.\n";
        return false;
    }

    std::cout << "Image successfully saved: " << filename << "\n";
    return true;
}
