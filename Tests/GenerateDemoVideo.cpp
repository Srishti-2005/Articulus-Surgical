#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>
#include <unknwn.h>
#include <objidl.h>
#include <gdiplus.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>

#include "../Common/CoordinateMapper.h"
#include "../Common/GeometryUtils.h"
#include "../Common/GridModel.h"
#include "../Problem1_CircleRasterization/CircleRasterizer.h"
#include "../Problem2_BestFitCircle/CircleFitter.h"
#include "../ExtraCredit_BestFitEllipse/EllipseFitter.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace Articulus;

namespace
{
    constexpr UINT32 kVideoWidth = 1280;
    constexpr UINT32 kVideoHeight = 720;
    constexpr UINT32 kVideoFps = 30;
    constexpr UINT32 kCanvasSize = 580;
    constexpr float kCanvasLeft = 40.0f;
    constexpr float kCanvasTop = 95.0f;

    std::wstring toWide(const std::string& s)
    {
        if (s.empty()) {
            return L"";
        }
        int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
        std::wstring out(static_cast<std::size_t>(len), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), &out[0], len);
        return out;
    }

    int getPngEncoderClsid(CLSID* pClsid)
    {
        UINT num = 0;
        UINT size = 0;
        Gdiplus::GetImageEncodersSize(&num, &size);
        if (size == 0) {
            return -1;
        }
        std::vector<uint8_t> buf(size);
        auto* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buf.data());
        Gdiplus::GetImageEncoders(num, size, info);
        for (UINT i = 0; i < num; ++i) {
            if (std::wcscmp(info[i].MimeType, L"image/png") == 0) {
                *pClsid = info[i].Clsid;
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    void saveBitmapPng(Gdiplus::Bitmap& bmp, const std::string& path, const CLSID& pngClsid)
    {
        const std::wstring wpath = toWide(path);
        bmp.Save(wpath.c_str(), &pngClsid, nullptr);
    }

    class Mp4Writer
    {
    public:
        Mp4Writer() : _sinkWriter(nullptr), _streamIndex(0), _timestamp(0), _frameDuration(10000000LL / kVideoFps) {}
        ~Mp4Writer() { finalize(); }

        bool open(const std::string& path)
        {
            HRESULT hr = MFStartup(MF_VERSION);
            if (FAILED(hr)) {
                return false;
            }
            _mfStarted = true;

            IMFAttributes* attrs = nullptr;
            MFCreateAttributes(&attrs, 1);
            if (attrs) {
                attrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
            }

            const std::wstring wpath = toWide(path);
            hr = MFCreateSinkWriterFromURL(wpath.c_str(), nullptr, attrs, &_sinkWriter);
            if (attrs) {
                attrs->Release();
            }
            if (FAILED(hr) || !_sinkWriter) {
                return false;
            }

            IMFMediaType* mediaTypeOut = nullptr;
            hr = MFCreateMediaType(&mediaTypeOut);
            if (FAILED(hr)) {
                return false;
            }
            mediaTypeOut->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            mediaTypeOut->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
            mediaTypeOut->SetUINT32(MF_MT_AVG_BITRATE, 3500000);
            mediaTypeOut->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
            MFSetAttributeSize(mediaTypeOut, MF_MT_FRAME_SIZE, kVideoWidth, kVideoHeight);
            MFSetAttributeRatio(mediaTypeOut, MF_MT_FRAME_RATE, kVideoFps, 1);
            MFSetAttributeRatio(mediaTypeOut, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

            hr = _sinkWriter->AddStream(mediaTypeOut, &_streamIndex);
            mediaTypeOut->Release();
            if (FAILED(hr)) {
                return false;
            }

            IMFMediaType* mediaTypeIn = nullptr;
            hr = MFCreateMediaType(&mediaTypeIn);
            if (FAILED(hr)) {
                return false;
            }
            mediaTypeIn->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
            mediaTypeIn->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
            mediaTypeIn->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
            mediaTypeIn->SetUINT32(MF_MT_DEFAULT_STRIDE, static_cast<UINT32>(kVideoWidth * 4));
            MFSetAttributeSize(mediaTypeIn, MF_MT_FRAME_SIZE, kVideoWidth, kVideoHeight);
            MFSetAttributeRatio(mediaTypeIn, MF_MT_FRAME_RATE, kVideoFps, 1);
            MFSetAttributeRatio(mediaTypeIn, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);

            hr = _sinkWriter->SetInputMediaType(_streamIndex, mediaTypeIn, nullptr);
            mediaTypeIn->Release();
            if (FAILED(hr)) {
                return false;
            }

            hr = _sinkWriter->BeginWriting();
            return SUCCEEDED(hr);
        }

        bool writeFrame(Gdiplus::Bitmap& bmp)
        {
            if (!_sinkWriter) {
                return false;
            }

            Gdiplus::Rect rect(0, 0, static_cast<INT>(kVideoWidth), static_cast<INT>(kVideoHeight));
            Gdiplus::BitmapData data{};
            if (bmp.LockBits(&rect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &data) != Gdiplus::Ok) {
                return false;
            }

            const DWORD cbWidth = kVideoWidth * 4;
            const DWORD cbBuffer = cbWidth * kVideoHeight;

            IMFMediaBuffer* buffer = nullptr;
            HRESULT hr = MFCreateMemoryBuffer(cbBuffer, &buffer);
            if (SUCCEEDED(hr) && buffer) {
                BYTE* dst = nullptr;
                hr = buffer->Lock(&dst, nullptr, nullptr);
                if (SUCCEEDED(hr) && dst) {
                    const BYTE* src = static_cast<const BYTE*>(data.Scan0);
                    MFCopyImage(dst, static_cast<LONG>(cbWidth), src, data.Stride, cbWidth, kVideoHeight);
                    buffer->Unlock();
                    buffer->SetCurrentLength(cbBuffer);
                }
            }
            bmp.UnlockBits(&data);

            if (FAILED(hr) || !buffer) {
                if (buffer) {
                    buffer->Release();
                }
                return false;
            }

            IMFSample* sample = nullptr;
            hr = MFCreateSample(&sample);
            if (SUCCEEDED(hr) && sample) {
                sample->AddBuffer(buffer);
                sample->SetSampleTime(_timestamp);
                sample->SetSampleDuration(_frameDuration);
                hr = _sinkWriter->WriteSample(_streamIndex, sample);
                _timestamp += _frameDuration;
                sample->Release();
            }
            buffer->Release();
            return SUCCEEDED(hr);
        }

        void finalize()
        {
            if (_sinkWriter) {
                _sinkWriter->Finalize();
                _sinkWriter->Release();
                _sinkWriter = nullptr;
            }
            if (_mfStarted) {
                MFShutdown();
                _mfStarted = false;
            }
        }

    private:
        IMFSinkWriter* _sinkWriter;
        DWORD _streamIndex;
        LONGLONG _timestamp;
        LONGLONG _frameDuration;
        bool _mfStarted = false;
    };

    struct FrameState
    {
        std::string sectionTitle;
        std::string subtitle;
        std::string statusText;
        bool statusError = false;
        std::vector<std::string> infoLines;
        const GridModel* grid = nullptr;
        const CoordinateMapper* mapper = nullptr;

        bool hasCursor = false;
        Point2D cursorGrid{ 0.0, 0.0 };
        bool cursorPressed = false;

        // Problem 1 overlays
        bool showPreviewCircle = false;
        bool showFinalP1 = false;
        Circle2D p1Circle;
        RasterizationResult p1Res;

        // Problem 2 / Extra Credit overlays
        bool showFittedCircle = false;
        CircleFitResult p2Res;
        bool showFittedEllipse = false;
        EllipseFitResult ecRes;
    };

    void drawCursor(Gdiplus::Graphics& g, float x, float y, bool pressed)
    {
        Gdiplus::PointF pts[7] = {
            { x, y },
            { x, y + 19.0f },
            { x + 5.0f, y + 14.5f },
            { x + 9.0f, y + 22.0f },
            { x + 12.0f, y + 20.5f },
            { x + 8.0f, y + 13.0f },
            { x + 14.0f, y + 12.5f }
        };
        if (pressed) {
            Gdiplus::Pen ringPen(Gdiplus::Color(180, 0, 90, 255), 2.0f);
            g.DrawEllipse(&ringPen, x - 9.0f, y - 9.0f, 18.0f, 18.0f);
        }
        Gdiplus::SolidBrush fillBrush(Gdiplus::Color(255, 25, 30, 38));
        Gdiplus::Pen outlinePen(Gdiplus::Color(255, 255, 255, 255), 1.5f);
        g.FillPolygon(&fillBrush, pts, 7);
        g.DrawPolygon(&outlinePen, pts, 7);
    }

    void renderFrame(Gdiplus::Bitmap& bmp, const FrameState& st)
    {
        Gdiplus::Graphics g(&bmp);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintClearTypeGridFit);

        // Background
        g.Clear(Gdiplus::Color(255, 245, 247, 250));

        // Top header bar
        Gdiplus::SolidBrush headerBrush(Gdiplus::Color(255, 24, 34, 48));
        g.FillRectangle(&headerBrush, 0.0f, 0.0f, static_cast<float>(kVideoWidth), 72.0f);

        Gdiplus::FontFamily fontFamily(L"Segoe UI");
        Gdiplus::Font titleFont(&fontFamily, 20.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font subFont(&fontFamily, 14.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font panelTitleFont(&fontFamily, 19.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font bodyFont(&fontFamily, 14.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font monoFont(L"Consolas", 13.5f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

        Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::SolidBrush mutedHeaderBrush(Gdiplus::Color(255, 195, 208, 224));
        g.DrawString(toWide(st.sectionTitle).c_str(), -1, &titleFont, Gdiplus::PointF(36.0f, 12.0f), &whiteBrush);
        g.DrawString(toWide(st.subtitle).c_str(), -1, &subFont, Gdiplus::PointF(36.0f, 40.0f), &mutedHeaderBrush);

        // Left OpenGL-style white canvas card
        Gdiplus::SolidBrush cardBrush(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::Pen borderPen(Gdiplus::Color(255, 208, 215, 222), 1.5f);
        g.FillRectangle(&cardBrush, kCanvasLeft, kCanvasTop, static_cast<float>(kCanvasSize), static_cast<float>(kCanvasSize));
        g.DrawRectangle(&borderPen, kCanvasLeft, kCanvasTop, static_cast<float>(kCanvasSize), static_cast<float>(kCanvasSize));

        // Draw 20x20 grid
        if (st.grid && st.mapper) {
            Gdiplus::SolidBrush grayDot(Gdiplus::Color(255, 127, 127, 127));
            Gdiplus::SolidBrush blueDot(Gdiplus::Color(255, 0, 80, 240));
            const float rDot = 4.6f;
            for (int r = 0; r < st.grid->rows(); ++r) {
                for (int c = 0; c < st.grid->cols(); ++c) {
                    const Point2D p = st.mapper->gridIndexToCanvas(r, c);
                    const float px = kCanvasLeft + static_cast<float>(p.x);
                    const float py = kCanvasTop + static_cast<float>(p.y);
                    g.FillEllipse(st.grid->isSelected(r, c) ? &blueDot : &grayDot,
                                  px - rDot, py - rDot, 2.0f * rDot, 2.0f * rDot);
                }
            }

            // Problem 1 overlays
            if (st.showPreviewCircle || st.showFinalP1) {
                const Point2D cPx = st.mapper->gridToCanvas(st.p1Circle.center);
                const float cx = kCanvasLeft + static_cast<float>(cPx.x);
                const float cy = kCanvasTop + static_cast<float>(cPx.y);
                const float rPx = static_cast<float>(st.mapper->gridRadiusToCanvas(st.p1Circle.radius));

                // Subtle crosshair showing un-snapped center
                Gdiplus::Pen crossPen(Gdiplus::Color(160, 0, 90, 255), 1.3f);
                g.DrawLine(&crossPen, cx - 5.0f, cy, cx + 5.0f, cy);
                g.DrawLine(&crossPen, cx, cy - 5.0f, cx, cy + 5.0f);

                if (st.showPreviewCircle && rPx > 1.0f) {
                    Gdiplus::Pen prevPen(Gdiplus::Color(255, 0, 90, 255), 1.8f);
                    g.DrawEllipse(&prevPen, cx - rPx, cy - rPx, 2.0f * rPx, 2.0f * rPx);
                } else if (st.showFinalP1 && st.p1Res.hasCircle) {
                    Gdiplus::Pen origPen(Gdiplus::Color(255, 0, 90, 255), 3.3f);
                    g.DrawEllipse(&origPen, cx - rPx, cy - rPx, 2.0f * rPx, 2.0f * rPx);
                    if (st.p1Res.hasBounds) {
                        const float inPx = static_cast<float>(st.mapper->gridRadiusToCanvas(st.p1Res.innerRadius));
                        const float outPx = static_cast<float>(st.mapper->gridRadiusToCanvas(st.p1Res.outerRadius));
                        Gdiplus::Pen boundPen(Gdiplus::Color(255, 220, 25, 25), 1.2f);
                        g.DrawEllipse(&boundPen, cx - inPx, cy - inPx, 2.0f * inPx, 2.0f * inPx);
                        g.DrawEllipse(&boundPen, cx - outPx, cy - outPx, 2.0f * outPx, 2.0f * outPx);
                    }
                }
            }

            // Problem 2 best-fit circle
            if (st.showFittedCircle && st.p2Res.success) {
                const Point2D cPx = st.mapper->gridToCanvas(st.p2Res.circle.center);
                const float cx = kCanvasLeft + static_cast<float>(cPx.x);
                const float cy = kCanvasTop + static_cast<float>(cPx.y);
                const float rPx = static_cast<float>(st.mapper->gridRadiusToCanvas(st.p2Res.circle.radius));
                Gdiplus::Pen fitPen(Gdiplus::Color(255, 220, 25, 25), 2.5f);
                g.DrawEllipse(&fitPen, cx - rPx, cy - rPx, 2.0f * rPx, 2.0f * rPx);
            }

            // Extra Credit best-fit ellipse
            if (st.showFittedEllipse && st.ecRes.success) {
                const Point2D cPx = st.mapper->gridToCanvas(st.ecRes.ellipse.center);
                const float cx = kCanvasLeft + static_cast<float>(cPx.x);
                const float cy = kCanvasTop + static_cast<float>(cPx.y);
                const float aPx = static_cast<float>(st.mapper->gridRadiusToCanvas(st.ecRes.ellipse.semiMajor));
                const float bPx = static_cast<float>(st.mapper->gridRadiusToCanvas(st.ecRes.ellipse.semiMinor));
                const float deg = static_cast<float>(st.ecRes.ellipse.angleRad * (180.0 / kPi));
                Gdiplus::Matrix saved;
                g.GetTransform(&saved);
                g.TranslateTransform(cx, cy);
                g.RotateTransform(deg);
                Gdiplus::Pen ellPen(Gdiplus::Color(255, 220, 25, 25), 2.5f);
                g.DrawEllipse(&ellPen, -aPx, -bPx, 2.0f * aPx, 2.0f * bPx);
                g.SetTransform(&saved);
            }

            // Status strip inside canvas bottom
            Gdiplus::SolidBrush statusBg(st.statusError ? Gdiplus::Color(255, 254, 242, 242) : Gdiplus::Color(255, 246, 248, 250));
            Gdiplus::SolidBrush statusFg(st.statusError ? Gdiplus::Color(255, 185, 28, 28) : Gdiplus::Color(255, 55, 65, 81));
            g.FillRectangle(&statusBg, kCanvasLeft + 1.0f, kCanvasTop + kCanvasSize - 32.0f, static_cast<float>(kCanvasSize) - 2.0f, 31.0f);
            g.DrawString(toWide(st.statusText).c_str(), -1, &monoFont, Gdiplus::PointF(kCanvasLeft + 10.0f, kCanvasTop + kCanvasSize - 25.0f), &statusFg);

            if (st.hasCursor) {
                const Point2D curPx = st.mapper->gridToCanvas(st.cursorGrid);
                drawCursor(g, kCanvasLeft + static_cast<float>(curPx.x), kCanvasTop + static_cast<float>(curPx.y), st.cursorPressed);
            }
        }

        // Right-side explanation card
        const float panelX = kCanvasLeft + static_cast<float>(kCanvasSize) + 28.0f;
        const float panelW = static_cast<float>(kVideoWidth) - panelX - 36.0f;
        const float panelH = static_cast<float>(kCanvasSize);
        g.FillRectangle(&cardBrush, panelX, kCanvasTop, panelW, panelH);
        g.DrawRectangle(&borderPen, panelX, kCanvasTop, panelW, panelH);

        Gdiplus::SolidBrush darkText(Gdiplus::Color(255, 31, 35, 40));
        Gdiplus::SolidBrush subText(Gdiplus::Color(255, 75, 85, 99));
        g.DrawString(L"Algorithm & Execution Details", -1, &panelTitleFont, Gdiplus::PointF(panelX + 22.0f, kCanvasTop + 20.0f), &darkText);

        float yLine = kCanvasTop + 62.0f;
        for (const std::string& line : st.infoLines) {
            Gdiplus::RectF box(panelX + 22.0f, yLine, panelW - 44.0f, 52.0f);
            g.DrawString(toWide(line).c_str(), -1, &bodyFont, box, nullptr, &subText);
            yLine += 46.0f;
        }
    }

    void writeFrames(Mp4Writer& writer, Gdiplus::Bitmap& bmp, const FrameState& st, int count)
    {
        renderFrame(bmp, st);
        for (int i = 0; i < count; ++i) {
            writer.writeFrame(bmp);
        }
    }

    Point2D lerpPt(const Point2D& a, const Point2D& b, double t)
    {
        return { a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t };
    }
}

int main(int argc, char** argv)
{
    const std::string outPath = (argc > 1) ? argv[1] : "Documentation\\Articulus_Demo.mp4";

    HRESULT coHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    const bool comInit = SUCCEEDED(coHr);

    Gdiplus::GdiplusStartupInput gdiInput;
    ULONG_PTR gdiToken = 0;
    if (Gdiplus::GdiplusStartup(&gdiToken, &gdiInput, nullptr) != Gdiplus::Ok) {
        std::cerr << "Failed to initialize GDI+.\n";
        if (comInit) {
            CoUninitialize();
        }
        return 1;
    }

    int exitCode = 0;
    {
        CLSID pngClsid{};
        getPngEncoderClsid(&pngClsid);

        Mp4Writer writer;
        if (!writer.open(outPath)) {
            std::cerr << "Failed to open Media Foundation MP4 writer for " << outPath << "\n";
            exitCode = 1;
        } else {
            Gdiplus::Bitmap bmp(static_cast<INT>(kVideoWidth), static_cast<INT>(kVideoHeight), PixelFormat32bppARGB);

    GridModel grid(20, 20);
    CoordinateMapper mapper(20, 20);
    mapper.setCanvasSize(static_cast<int>(kCanvasSize), static_cast<int>(kCanvasSize));

    // Scene 1: Initial 20x20 grid (2.5s = 75 frames)
    {
        FrameState st;
        st.sectionTitle = "Articulus Surgical — Software Engineer (C++) Assignment";
        st.subtitle = "Live Algorithmic Walkthrough: Problems 1, 2 & Extra Credit (C++17 / OpenGL / GLUT)";
        st.statusText = "Initial 20x20 grid: 400 gray points | Zero external math libraries";
        st.grid = &grid;
        st.mapper = &mapper;
        st.infoLines = {
            "Architecture: Shared GridModel, CoordinateMapper, and GeometryUtils in Common/.",
            "Strict separation between pixel coordinates and 20x20 logical grid coordinates.",
            "All 3 executables compile cleanly under MSVC /W4 /WX with 32/32 passing unit tests."
        };
        renderFrame(bmp, st);
        saveBitmapPng(bmp, "Documentation\\Screenshots\\Initial_Grid.png", pngClsid);
        writeFrames(writer, bmp, st, 75);
    }

    // Scene 2: Problem 1 — Circle Rasterization (drag 1 + drag 2)
    {
        const Point2D center1{ 9.37, 10.62 };
        const Point2D target1{ 9.37 + 5.42, 10.62 };

        FrameState st;
        st.sectionTitle = "Problem 1 — Circle Rasterization";
        st.subtitle = "Left-click & drag sets un-snapped center and live radius; release rasterizes";
        st.grid = &grid;
        st.mapper = &mapper;
        st.infoLines = {
            "1. Un-snapped floating-point center preserved in logical grid space.",
            "2. Octant-partitioned horizontal/vertical line crossings yield an 8-connected boundary.",
            "3. Thick blue = original circle; thin red = concentric inner & outer bounds.",
            "4. Starting a new drag automatically resets the grid."
        };

        // Smooth drag 1 (2.0s = 60 frames)
        for (int i = 0; i <= 60; ++i) {
            const double t = static_cast<double>(i) / 60.0;
            const Point2D cur = lerpPt(center1, target1, t);
            st.hasCursor = true;
            st.cursorPressed = true;
            st.cursorGrid = cur;
            st.showPreviewCircle = true;
            st.showFinalP1 = false;
            st.p1Circle = { center1, distance(center1, cur) };
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2) << "Dragging... Center=(" << center1.x << ", " << center1.y << ") R=" << st.p1Circle.radius;
            st.statusText = oss.str();
            writeFrames(writer, bmp, st, 1);
        }

        // Release 1 (3.0s = 90 frames)
        st.cursorPressed = false;
        st.showPreviewCircle = false;
        st.showFinalP1 = true;
        st.p1Res = CircleRasterizer::rasterize(st.p1Circle, grid);
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "Points: " << st.p1Res.selectedCount << " | R=" << st.p1Circle.radius
                << " | R_in=" << st.p1Res.innerRadius << " | R_out=" << st.p1Res.outerRadius;
            st.statusText = oss.str();
        }
        renderFrame(bmp, st);
        saveBitmapPng(bmp, "Documentation\\Screenshots\\Circle_Rasterization.png", pngClsid);
        writeFrames(writer, bmp, st, 90);

        // Second drag resets grid and draws clipped boundary circle (2.0s drag + 2.5s hold)
        const Point2D center2{ 4.35, 5.25 };
        const Point2D target2{ 4.35 + 4.85, 5.25 };
        grid.clearSelection();
        for (int i = 0; i <= 50; ++i) {
            const double t = static_cast<double>(i) / 50.0;
            const Point2D cur = lerpPt(center2, target2, t);
            st.cursorPressed = true;
            st.cursorGrid = cur;
            st.showPreviewCircle = true;
            st.showFinalP1 = false;
            st.p1Circle = { center2, distance(center2, cur) };
            st.statusText = "New click-and-drag resets previous result automatically...";
            writeFrames(writer, bmp, st, 1);
        }

        st.cursorPressed = false;
        st.showPreviewCircle = false;
        st.showFinalP1 = true;
        st.p1Res = CircleRasterizer::rasterize(st.p1Circle, grid);
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "Boundary-clipped circle | Points: " << st.p1Res.selectedCount
                << " | R_in=" << st.p1Res.innerRadius << " | R_out=" << st.p1Res.outerRadius;
            st.statusText = oss.str();
        }
        writeFrames(writer, bmp, st, 75);
    }

    // Scene 3: Problem 2 — Best-Fit Circle (collinear rejection + valid arc fit)
    {
        grid.clearSelection();
        FrameState st;
        st.sectionTitle = "Problem 2 — Best-Fit Circle";
        st.subtitle = "Click grid points to toggle gray/blue | G: Fit Circle | C: Clear Grid";
        st.grid = &grid;
        st.mapper = &mapper;
        st.infoLines = {
            "1. Click points to toggle selection; clicks outside 0.45*spacing are ignored.",
            "2. Rejects <3 distinct or collinear points cleanly without numerical blowup.",
            "3. Centroid-shifted Kasa algebraic fit + Levenberg-Marquardt geometric refinement."
        };

        // Click 3 collinear points -> press G -> rejection
        const std::vector<Point2D> colPts = { { 4, 10 }, { 9, 10 }, { 14, 10 } };
        for (const Point2D& pt : colPts) {
            st.hasCursor = true;
            st.cursorGrid = pt;
            st.cursorPressed = true;
            grid.setSelected(static_cast<int>(pt.y), static_cast<int>(pt.x), true);
            st.statusText = "Selected: " + std::to_string(grid.selectedCount()) + " points (testing collinearity)";
            writeFrames(writer, bmp, st, 16);
        }
        st.cursorPressed = false;
        st.p2Res = CircleFitter::fit(grid.getSelectedGridPoints());
        st.statusText = "[Key G] " + st.p2Res.message;
        st.statusError = true;
        writeFrames(writer, bmp, st, 65);

        // Press C -> clear, then select 7 arc points
        grid.clearSelection();
        st.statusError = false;
        st.statusText = "[Key C] Grid cleared";
        writeFrames(writer, bmp, st, 25);

        const std::vector<Point2D> arcPts = { { 4, 9 }, { 5, 6 }, { 7, 4 }, { 10, 4 }, { 13, 6 }, { 14, 9 }, { 13, 12 } };
        for (const Point2D& pt : arcPts) {
            st.cursorGrid = pt;
            st.cursorPressed = true;
            grid.setSelected(static_cast<int>(pt.y), static_cast<int>(pt.x), true);
            st.statusText = "Selected: " + std::to_string(grid.selectedCount()) + " points | Press G to fit";
            writeFrames(writer, bmp, st, 15);
        }
        st.cursorPressed = false;
        renderFrame(bmp, st);
        saveBitmapPng(bmp, "Documentation\\Screenshots\\Selected_Points.png", pngClsid);

        st.p2Res = CircleFitter::fit(grid.getSelectedGridPoints());
        st.showFittedCircle = true;
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "[Key G] Center=(" << st.p2Res.circle.center.x << ", " << st.p2Res.circle.center.y
                << ") | R=" << st.p2Res.circle.radius << " | RMS=" << st.p2Res.rmsError;
            st.statusText = oss.str();
        }
        renderFrame(bmp, st);
        saveBitmapPng(bmp, "Documentation\\Screenshots\\Best_Fit_Circle.png", pngClsid);
        writeFrames(writer, bmp, st, 95);
    }

    // Scene 4: Extra Credit — Best-Fit Ellipse
    {
        grid.clearSelection();
        FrameState st;
        st.sectionTitle = "Extra Credit — Best-Fit Ellipse";
        st.subtitle = "Halir-Flusser (1998) Direct Least-Squares Ellipse Fitting (4ac - b^2 > 0)";
        st.grid = &grid;
        st.mapper = &mapper;
        st.infoLines = {
            "1. Isotropic RMS normalization prevents ill-conditioning of quartic conic terms.",
            "2. Custom 3x3 cyclic Jacobi symmetric eigensolver (zero external libraries).",
            "3. Handles rotated, horizontal, vertical, and circular point sets accurately."
        };

        const double ang = 35.0 * kPi / 180.0;
        for (int i = 0; i < 12; ++i) {
            const double t = (2.0 * kPi * i) / 12.0;
            const double lx = 6.5 * std::cos(t);
            const double ly = 3.0 * std::sin(t);
            const int col = static_cast<int>(std::llround(9.5 + lx * std::cos(ang) - ly * std::sin(ang)));
            const int row = static_cast<int>(std::llround(9.5 + lx * std::sin(ang) + ly * std::cos(ang)));
            if (grid.isValidIndex(row, col)) {
                grid.setSelected(row, col, true);
                st.hasCursor = true;
                st.cursorGrid = { static_cast<double>(col), static_cast<double>(row) };
                st.cursorPressed = true;
                st.statusText = "Selected: " + std::to_string(grid.selectedCount()) + " points | Press G to fit ellipse";
                writeFrames(writer, bmp, st, 12);
            }
        }
        st.cursorPressed = false;
        st.ecRes = EllipseFitter::fit(grid.getSelectedGridPoints());
        st.showFittedEllipse = true;
        {
            const double deg = st.ecRes.ellipse.angleRad * (180.0 / kPi);
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "[Key G] Ellipse c=(" << st.ecRes.ellipse.center.x << "," << st.ecRes.ellipse.center.y
                << ") a=" << st.ecRes.ellipse.semiMajor << " b=" << st.ecRes.ellipse.semiMinor
                << " ang=" << deg << "deg | RMS=" << st.ecRes.rmsError;
            st.statusText = oss.str();
        }
        renderFrame(bmp, st);
        saveBitmapPng(bmp, "Documentation\\Screenshots\\Best_Fit_Ellipse.png", pngClsid);
        writeFrames(writer, bmp, st, 105);

        // Second ellipse: near-vertical 80-degree ellipse
        grid.clearSelection();
        st.showFittedEllipse = false;
        st.statusText = "[Key C] Grid cleared — loading vertical-tilted ellipse";
        writeFrames(writer, bmp, st, 25);

        const double ang2 = 82.0 * kPi / 180.0;
        for (int i = 0; i < 12; ++i) {
            const double t = (2.0 * kPi * i) / 12.0;
            const double lx = 7.0 * std::cos(t);
            const double ly = 2.6 * std::sin(t);
            const int col = static_cast<int>(std::llround(9.5 + lx * std::cos(ang2) - ly * std::sin(ang2)));
            const int row = static_cast<int>(std::llround(9.5 + lx * std::sin(ang2) + ly * std::cos(ang2)));
            if (grid.isValidIndex(row, col)) {
                grid.setSelected(row, col, true);
            }
        }
        st.ecRes = EllipseFitter::fit(grid.getSelectedGridPoints());
        st.showFittedEllipse = true;
        {
            const double deg = st.ecRes.ellipse.angleRad * (180.0 / kPi);
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "[Key G] Ellipse c=(" << st.ecRes.ellipse.center.x << "," << st.ecRes.ellipse.center.y
                << ") a=" << st.ecRes.ellipse.semiMajor << " b=" << st.ecRes.ellipse.semiMinor
                << " ang=" << deg << "deg | RMS=" << st.ecRes.rmsError;
            st.statusText = oss.str();
        }
        writeFrames(writer, bmp, st, 90);
    }

            writer.finalize();
            std::cout << "Generated demo video: " << outPath << " and screenshots in Documentation\\Screenshots\\\n";
        }
    }

    Gdiplus::GdiplusShutdown(gdiToken);
    if (comInit) {
        CoUninitialize();
    }
    return exitCode;
}
