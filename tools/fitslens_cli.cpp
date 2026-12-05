// Outil de test : génère la vignette d'un fichier FITS en PNG.
//   fitslens_cli <entree.fits> <sortie.png> [taille] [--dll chemin\fitslens.dll]
// Avec --dll, passe par l'objet COM de la DLL (même chemin que l'Explorateur).
#include <windows.h>
#include <shlwapi.h>
#include <thumbcache.h>
#include <wincodec.h>

#include <cstdio>
#include <string>
#include <vector>

#include "render.h"

namespace {

class FileSource : public fits::ByteSource {
public:
    explicit FileSource(FILE* f) : m_f(f) {}
    bool read(uint64_t offset, void* buf, size_t n) override {
        if (_fseeki64(m_f, int64_t(offset), SEEK_SET) != 0) return false;
        return fread(buf, 1, n, m_f) == n;
    }

private:
    FILE* m_f;
};

bool savePng(const wchar_t* path, int w, int h, const std::vector<uint8_t>& bgra) {
    IWICImagingFactory* factory = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    bool ok = false;
    do {
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(&factory)))) break;
        if (FAILED(factory->CreateStream(&stream))) break;
        if (FAILED(stream->InitializeFromFilename(path, GENERIC_WRITE))) break;
        if (FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder))) break;
        if (FAILED(encoder->Initialize(stream, WICBitmapEncoderNoCache))) break;
        if (FAILED(encoder->CreateNewFrame(&frame, nullptr))) break;
        if (FAILED(frame->Initialize(nullptr))) break;
        if (FAILED(frame->SetSize(UINT(w), UINT(h)))) break;
        WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
        if (FAILED(frame->SetPixelFormat(&fmt))) break;
        if (FAILED(frame->WritePixels(UINT(h), UINT(w * 4), UINT(bgra.size()),
                                      const_cast<BYTE*>(bgra.data())))) break;
        if (FAILED(frame->Commit()) || FAILED(encoder->Commit())) break;
        ok = true;
    } while (false);
    if (frame) frame->Release();
    if (encoder) encoder->Release();
    if (stream) stream->Release();
    if (factory) factory->Release();
    return ok;
}

bool viaDll(const wchar_t* dll, const wchar_t* in, int size, fits::Bitmap& out) {
    HMODULE mod = LoadLibraryW(dll);
    if (!mod) { fwprintf(stderr, L"LoadLibrary a echoue (%lu)\n", GetLastError()); return false; }
    using GetClassObjectFn = HRESULT(STDAPICALLTYPE*)(REFCLSID, REFIID, void**);
    auto getClassObject = reinterpret_cast<GetClassObjectFn>(GetProcAddress(mod, "DllGetClassObject"));
    if (!getClassObject) return false;

    static const CLSID clsid = {0x960e4acc, 0xddcc, 0x4e0e, {0x8a, 0x59, 0x9d, 0x09, 0x90, 0x91, 0x44, 0xf0}};
    IClassFactory* factory = nullptr;
    IInitializeWithStream* init = nullptr;
    IThumbnailProvider* provider = nullptr;
    IStream* stream = nullptr;
    HBITMAP hbmp = nullptr;
    bool ok = false;
    do {
        if (FAILED(getClassObject(clsid, IID_PPV_ARGS(&factory)))) break;
        if (FAILED(factory->CreateInstance(nullptr, IID_PPV_ARGS(&init)))) break;
        if (FAILED(SHCreateStreamOnFileEx(in, STGM_READ | STGM_SHARE_DENY_NONE, 0, FALSE, nullptr, &stream))) break;
        if (FAILED(init->Initialize(stream, STGM_READ))) break;
        if (FAILED(init->QueryInterface(IID_PPV_ARGS(&provider)))) break;
        WTS_ALPHATYPE alpha;
        HRESULT hr = provider->GetThumbnail(UINT(size), &hbmp, &alpha);
        if (FAILED(hr)) { fwprintf(stderr, L"GetThumbnail a echoue (0x%08lx)\n", hr); break; }

        BITMAP bm;
        GetObjectW(hbmp, sizeof(bm), &bm);
        out.width = bm.bmWidth;
        out.height = bm.bmHeight;
        out.bgra.resize(size_t(bm.bmWidth) * bm.bmHeight * 4);
        BITMAPINFO bmi = {};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = bm.bmWidth;
        bmi.bmiHeader.biHeight = -bm.bmHeight;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        HDC dc = GetDC(nullptr);
        ok = GetDIBits(dc, hbmp, 0, UINT(bm.bmHeight), out.bgra.data(), &bmi, DIB_RGB_COLORS) == bm.bmHeight;
        ReleaseDC(nullptr, dc);
    } while (false);
    if (hbmp) DeleteObject(hbmp);
    if (provider) provider->Release();
    if (stream) stream->Release();
    if (init) init->Release();
    if (factory) factory->Release();
    return ok;
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc < 3) {
        fwprintf(stderr, L"usage: fitslens_cli <entree.fits> <sortie.png> [taille=256] [--dll fitslens.dll]\n");
        return 2;
    }
    const wchar_t* in = argv[1];
    const wchar_t* outPath = argv[2];
    int size = 256;
    const wchar_t* dll = nullptr;
    for (int i = 3; i < argc; ++i) {
        if (wcscmp(argv[i], L"--dll") == 0 && i + 1 < argc) dll = argv[++i];
        else size = _wtoi(argv[i]);
    }
    if (size <= 0) size = 256;

    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    fits::Bitmap bmp;
    LARGE_INTEGER t0, t1, freq;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&t0);
    if (dll) {
        if (!viaDll(dll, in, size, bmp)) { CoUninitialize(); return 1; }
    } else {
        FILE* f = nullptr;
        if (_wfopen_s(&f, in, L"rb") != 0 || !f) { fwprintf(stderr, L"impossible d'ouvrir %ls\n", in); return 1; }
        FileSource src(f);
        std::string err;
        bool ok = fits::renderThumbnail(src, size, bmp, &err);
        fclose(f);
        if (!ok) { fprintf(stderr, "erreur : %s\n", err.c_str()); CoUninitialize(); return 1; }
    }
    QueryPerformanceCounter(&t1);
    double ms = 1000.0 * double(t1.QuadPart - t0.QuadPart) / double(freq.QuadPart);

    bool ok = savePng(outPath, bmp.width, bmp.height, bmp.bgra);
    CoUninitialize();
    if (!ok) { fwprintf(stderr, L"ecriture PNG impossible\n"); return 1; }
    wprintf(L"%ls -> %dx%d en %.1f ms\n", outPath, bmp.width, bmp.height, ms);
    return 0;
}
