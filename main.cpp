#include <iostream>
#include <fstream>
#include <cstdint>
#include <string>
#include <vector>
#include "fractal_ispc.h"

#define _USE_MATH_DEFINES
#include <math.h>

struct CLIOptions {
    int power = 5;
    int maxIterations = 50;
    int width = 800;
    int height = 600;
    std::string outputFile = "fractal.ppm";
    bool help = false;
};

struct View {
    float minX, maxX;
    float minY, maxY;
};

CLIOptions parseCLI(int argc, char** argv);
void printHelp();
void calculateRoots(int power, float *rootsRe, float *rootsIm);
void adjustViewAspect(View& view, unsigned int screenWidth, unsigned int screenHeight);
void savePPM(const std::string& filename, const uint32_t* buffer, int width, int height);

int main(int argc, char *argv[]) {

    // CLI parsing
    CLIOptions opts = parseCLI(argc, argv);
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

    std::vector<uint32_t> imageBuffer(width * height);

            ispc::fractal_ispc(view.minX, view.minY, view.maxX, view.maxY,
                        width, height,
                        maxIterations, power,
                        rootsRe.data(), rootsIm.data(),
                   imageBuffer.data());

    savePPM(opts.outputFile, imageBuffer.data(), width, height);

    return 0;
}

CLIOptions parseCLI(int argc, char** argv) {
    CLIOptions opts;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];

        if ((arg == "-n" || arg == "--power") && i + 1 < argc) {
            int val = std::stoi(argv[++i]);
            if (val > 0) opts.power = val;
            else opts.help = true;
        }
        else if ((arg == "-i" || arg == "--max-iterations") && i + 1 < argc) {
            int val = std::stoi(argv[++i]);
            if (val > 0) opts.maxIterations = val;
            else opts.help = true;
        }
        else if ((arg == "-W" || arg == "--width") && i + 1 < argc) {
            int val = std::stoi(argv[++i]);
            if (val > 0) opts.width = val;
            else opts.help = true;
        }
        else if ((arg == "-H" || arg == "--height") && i + 1 < argc) {
            int val = std::stoi(argv[++i]);
            if (val > 0) opts.height = val;
            else opts.help = true;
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
            opts.help = true;
        }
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

void savePPM(const std::string& filename, const uint32_t* buffer, int width, int height)
{
    std::ofstream f(filename, std::ios::binary);
    
    if (!f.is_open()) {
        std::cerr << "Error: could not open file '" << filename << "' for writing.\n";
        return;
    }

    f << "P6\n" << width << " " << height << "\n255\n";

    for (int i = 0; i < width * height; ++i)
    {
        uint32_t c = buffer[i];
        unsigned char rgb[3] = {
            static_cast<unsigned char>((c >> 16) & 0xFF),
            static_cast<unsigned char>((c >> 8) & 0xFF),
            static_cast<unsigned char>(c & 0xFF)
        };

        f.write(reinterpret_cast<char*>(rgb), 3);

        if (!f) { 
            std::cerr << "Error: failed writing pixel data to file '" << filename << "'.\n";
            return;
        }
    }

    f.close();

    if (!f) { 
        std::cerr << "Error: failed closing file '" << filename << "'.\n";
    } else {
        std::cout << "Image successfully saved: " << filename << "\n";
    }
}



