// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Tommy McLeroy. Part of recomp-common: https://github.com/tmcleroy/recomp-common
//
// The player's own pictures (src/own_pictures.h). Needs SDL 3 and stb: make own-pictures-test STB=<stb's folder>
#include "../src/own_pictures.cpp"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#undef NDEBUG
#include <cassert>
#include <iostream>

namespace p = recomp::pictures;
namespace fs = std::filesystem;

namespace {
void Jpeg(const fs::path &to) {
    std::vector<unsigned char> red(32 * 64 * 3);
    for (size_t i = 0; i < red.size(); i += 3) {
        red[i] = 250;
    }
    std::ofstream out(to, std::ios::binary);
    stbi_write_jpg_to_func([](void *to_file, void *data, int size) { static_cast<std::ofstream *>(to_file)->write(static_cast<char *>(data), size); }, &out,
                           32, 64, 3, red.data(), 95);
}
void Png(const fs::path &to) {
    SDL_Surface *surface = SDL_CreateSurface(16, 48, SDL_PIXELFORMAT_ABGR8888);
    SDL_FillSurfaceRect(surface, nullptr, 0xFF0000FFu); // (red)
    const auto name = to.u8string();
    assert(SDL_SavePNG(surface, reinterpret_cast<const char *>(name.c_str())));
    SDL_DestroySurface(surface);
}
void IsRed(const fs::path &file, int w, int h) {
    SDL_Surface *got = p::Load(file);
    assert(got && got->w == w && got->h == h && got->format == SDL_PIXELFORMAT_ABGR8888);
    const auto pixel = *static_cast<const uint32_t *>(got->pixels);
    assert((pixel & 0xFF) > 230 && ((pixel >> 8) & 0xFF) < 20 && (pixel >> 24) == 0xFF);
    SDL_DestroySurface(got);
}
bool Is(const char *a, const char *b) { return a && !std::strcmp(a, b); }
} // namespace

int main() {
    // (a folder with letters no Windows code page has all of)
    const fs::path dir = fs::temp_directory_path() / fs::path(u"own_pictures_test_Jo\u00e3o_\u65e5\u672c");
    fs::remove_all(dir);
    assert(p::Own(dir, "left").empty() && p::Stamp(dir).empty() && !p::Trouble(dir, false, false));
    fs::create_directories(dir);
    assert(!p::Trouble(dir, false, false));

    Png(dir / "Left.PNG");
    Jpeg(dir / "right.jpg");
    IsRed(p::Own(dir, "left"), 16, 48);
    IsRed(p::Own(dir, "right"), 32, 64);
    assert(!p::Trouble(dir, false, true) && !p::Load(dir) && !p::Load(dir / "none.png"));
    std::cout << "ok: a PNG and a JPEG, whatever the folder's name and the case\n";
    assert(Is(p::Trouble(dir, true, false), p::kOtherMode) && !p::Trouble(dir, true, true));
    std::cout << "ok: pictures for On while it is Split\n";

    fs::rename(dir / "Left.PNG", dir / "left.png.png");
    fs::rename(dir / "right.jpg", dir / "right.png"); // (a JPEG by another name)
    IsRed(p::Own(dir, "left"), 16, 48);
    IsRed(p::Own(dir, "right"), 32, 64);
    assert(!p::Trouble(dir, false, true));
    std::cout << "ok: an ending twice, and a wrong one\n";

    SDL_Surface *surface = p::Load(dir / "left.png.png");
    const auto bmp = (dir / "split.bmp").u8string();
    assert(SDL_SaveBMP(surface, reinterpret_cast<const char *>(bmp.c_str())));
    SDL_DestroySurface(surface);
    IsRed(p::Own(dir, "split"), 16, 48);
    // (a GIF of one red pixel)
    const unsigned char gif[] = {'G', 'I', 'F', '8', '9', 'a', 1, 0, 1, 0, 0x80, 0, 0, 0xFF, 0, 0, 0, 0, 0, 0x2C, 0, 0, 0, 0, 1, 0, 1, 0, 0, 2, 2, 0x44, 1, 0, 0x3B};
    std::ofstream(dir / "split.gif", std::ios::binary).write(reinterpret_cast<const char *>(gif), sizeof gif);
    fs::remove(dir / "split.bmp");
    IsRed(p::Own(dir, "split"), 1, 1);
    fs::remove(dir / "split.gif");
    std::cout << "ok: a BMP and a GIF\n";

    const std::string before = p::Stamp(dir);
    fs::rename(dir / "right.png", dir / "cover.png");
    fs::remove(dir / "left.png.png");
    assert(p::Stamp(dir) != before);
    assert(Is(p::Trouble(dir, false, false), p::kWrongName) && !p::Trouble(dir, false, true));
    std::ofstream(dir / "side-art.txt") << "making\ncover.png 1\n";
    assert(!p::Trouble(dir, false, false));
    std::cout << "ok: a picture by another name, and one the port made\n";

    std::ofstream(dir / "left.webp") << "RIFF....WEBP";
    assert(Is(p::Trouble(dir, false, true), p::kNotRead) && !p::Trouble(dir, true, true));
    fs::rename(dir / "left.webp", dir / "left.png");
    assert(Is(p::Trouble(dir, false, false), p::kNotRead) && !p::Load(p::Own(dir, "left")));
    std::ofstream(dir / "left.png", std::ios::binary) << "\xFF\xD8\xFF" << "cut short";
    assert(!p::Load(p::Own(dir, "left")));
    std::cout << "ok: a picture of another kind\n";
    fs::remove_all(dir);
}
