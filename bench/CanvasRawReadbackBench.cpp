/*
 * Copyright 2026 skia-canvas contributors
 *
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#include "bench/Benchmark.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkString.h"

// Isolate the pixel-format conversion cost involved in skia-canvas raw exports.
// The direct path writes RGBA premultiplied pixels; the baseline starts from N32
// premultiplied pixels and converts them to the same RGBA premultiplied output.
class CanvasRawReadbackBench final : public Benchmark {
public:
    explicit CanvasRawReadbackBench(bool directRGBA) : fDirectRGBA(directRGBA) {
        fName.printf("canvas_rawreadback_1280x720_%s_to_rgba_premul",
                     directRGBA ? "rgba" : "n32");
    }

protected:
    void onDelayedSetup() override {
        constexpr int kWidth = 1280;
        constexpr int kHeight = 720;
        const SkImageInfo srcInfo = fDirectRGBA
                ? SkImageInfo::Make(kWidth, kHeight, kRGBA_8888_SkColorType,
                                    kPremul_SkAlphaType, nullptr)
                : SkImageInfo::MakeN32Premul(kWidth, kHeight);
        const SkImageInfo dstInfo = SkImageInfo::Make(
                kWidth, kHeight, kRGBA_8888_SkColorType, kPremul_SkAlphaType, nullptr);

        if (!fSource.allocPixels(srcInfo) || !fDestination.allocPixels(dstInfo)) {
            fReady = false;
            return;
        }
        fSource.eraseColor(0x804080c0);
        fReady = fSource.peekPixels(&fSourcePixmap) &&
                 fDestination.peekPixels(&fDestinationPixmap);
    }

    const char* onGetName() override {
        return fName.c_str();
    }

    bool isSuitableFor(Backend backend) override {
        return backend == Backend::kNonRendering;
    }

    void onDraw(int loops, SkCanvas*) override {
        if (!fReady) {
            return;
        }
        for (int i = 0; i < loops; ++i) {
            fSourcePixmap.readPixels(fDestinationPixmap.info(),
                                     fDestinationPixmap.writable_addr(),
                                     fDestinationPixmap.rowBytes(), 0, 0);
        }
    }

private:
    const bool fDirectRGBA;
    bool fReady = false;
    SkBitmap fSource;
    SkBitmap fDestination;
    SkPixmap fSourcePixmap;
    SkPixmap fDestinationPixmap;
    SkString fName;

    using INHERITED = Benchmark;
};

DEF_BENCH(return new CanvasRawReadbackBench(false);)
DEF_BENCH(return new CanvasRawReadbackBench(true);)
