#include <windows.h>
#include <commdlg.h>

#include "codigo31/audio_buffer.hpp"
#include "codigo31/dsp/audio_analyzer.hpp"
#include "codigo31/dsp/mastering_chain.hpp"
#include "codigo31/dsp/mastering_presets.hpp"
#include "codigo31/io/wav_file.hpp"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <cwchar>
#include <iterator>
#include <utility>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {
constexpr int ID_SOURCE = 1001;
constexpr int ID_BROWSE_SOURCE = 1002;
constexpr int ID_OUTPUT = 1003;
constexpr int ID_BROWSE_OUTPUT = 1004;
constexpr int ID_PRESET = 1005;
constexpr int ID_FORMAT = 1006;
constexpr int ID_RENDER = 1007;
constexpr int ID_STATUS = 1008;
constexpr int ID_REPORT = 1009;
constexpr UINT WM_RENDER_DONE = WM_APP + 31;
constexpr std::size_t kBlockFrames = 4096;

HWND g_source = nullptr;
HWND g_output = nullptr;
HWND g_preset = nullptr;
HWND g_format = nullptr;
HWND g_status = nullptr;
HWND g_report = nullptr;
HWND g_render = nullptr;
HFONT g_font = nullptr;
HFONT g_title_font = nullptr;
HBRUSH g_window_brush = nullptr;
HBRUSH g_edit_brush = nullptr;
std::thread g_worker;
std::atomic_bool g_busy{false};
bool g_close_when_done = false;
std::wstring g_result;

void layout_controls(HWND hwnd) {
    RECT client{};
    GetClientRect(hwnd, &client);
    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    const int margin = 38;
    const int gap = 14;
    const int button_width = 190;
    const int field_width = std::max(180, width - margin * 2 - gap - button_width);
    const int half_width = std::max(180, (width - margin * 2 - gap) / 2);

    if (g_source) MoveWindow(g_source, margin, 198, field_width, 36, TRUE);
    if (HWND c = GetDlgItem(hwnd, ID_BROWSE_SOURCE))
        MoveWindow(c, margin + field_width + gap, 198, button_width, 36, TRUE);
    if (g_preset) MoveWindow(g_preset, margin, 286, half_width, 260, TRUE);
    if (g_format) MoveWindow(g_format, margin + half_width + gap, 286,
                              std::max(180, width - margin * 2 - half_width - gap), 150, TRUE);
    if (g_output) MoveWindow(g_output, margin, 380, field_width, 36, TRUE);
    if (HWND c = GetDlgItem(hwnd, ID_BROWSE_OUTPUT))
        MoveWindow(c, margin + field_width + gap, 380, button_width, 36, TRUE);
    if (g_render) MoveWindow(g_render, margin, 452, width - margin * 2, 54, TRUE);
    if (g_status) MoveWindow(g_status, margin, 568, width - margin * 2, 30, TRUE);
    if (g_report) MoveWindow(g_report, margin, 612, width - margin * 2,
                              std::max(90, height - 612 - margin), TRUE);
}

void set_status(const std::wstring& value) {
    SetWindowTextW(g_status, value.c_str());
}

void add_label(HWND parent, const wchar_t* value, int x, int y, int width, int height,
               int font_size = 10, bool bold = false) {
    (void)font_size;
    HWND control = CreateWindowW(L"STATIC", value, WS_CHILD | WS_VISIBLE,
        x, y, width, height, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(bold ? g_title_font : g_font), TRUE);
}

void draw_gold_button(const DRAWITEMSTRUCT& item) {
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const COLORREF background = pressed ? RGB(55, 45, 25) : RGB(29, 32, 38);
    const COLORREF foreground = disabled ? RGB(125, 125, 125) : RGB(225, 190, 92);
    HBRUSH brush = CreateSolidBrush(background);
    FillRect(item.hDC, &item.rcItem, brush);
    DeleteObject(brush);
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(185, 145, 55));
    HGDIOBJ old_pen = SelectObject(item.hDC, pen);
    HGDIOBJ old_brush = SelectObject(item.hDC, GetStockObject(HOLLOW_BRUSH));
    Rectangle(item.hDC, item.rcItem.left, item.rcItem.top,
              item.rcItem.right, item.rcItem.bottom);
    SelectObject(item.hDC, old_brush);
    SelectObject(item.hDC, old_pen);
    DeleteObject(pen);
    wchar_t label[128]{};
    GetWindowTextW(item.hwndItem, label, static_cast<int>(std::size(label)));
    SetBkMode(item.hDC, TRANSPARENT);
    SetTextColor(item.hDC, foreground);
    DrawTextW(item.hDC, label, -1, const_cast<RECT*>(&item.rcItem),
              DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

void browse_source(HWND hwnd) {
    wchar_t path[32768]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd;
    dialog.lpstrFilter = L"Audio WAV (*.wav)\0*.wav\0All files (*.*)\0*.*\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = static_cast<DWORD>(std::size(path));
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_EXPLORER;
    dialog.lpstrTitle = L"Seleccionar mezcla WAV";
    if (GetOpenFileNameW(&dialog)) {
        SetWindowTextW(g_source, path);
        std::filesystem::path output(path);
        output.replace_filename(output.stem().wstring() + L"_MASTER.wav");
        SetWindowTextW(g_output, output.c_str());
        set_status(L"Archivo cargado. Selecciona el preset y exporta tu master.");
    }
}

void browse_output(HWND hwnd) {
    wchar_t path[32768]{};
    GetWindowTextW(g_output, path, static_cast<int>(std::size(path)));
    OPENFILENAMEW dialog{};
    dialog.lStructSize = sizeof(dialog);
    dialog.hwndOwner = hwnd;
    dialog.lpstrFilter = L"WAV audio (*.wav)\0*.wav\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = static_cast<DWORD>(std::size(path));
    dialog.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT | OFN_EXPLORER;
    dialog.lpstrDefExt = L"wav";
    dialog.lpstrTitle = L"Guardar master";
    if (GetSaveFileNameW(&dialog)) SetWindowTextW(g_output, path);
}

codigo31::dsp::MasteringPreset selected_preset() {
    using codigo31::dsp::MasteringPreset;
    switch (SendMessageW(g_preset, CB_GETCURSEL, 0, 0)) {
        case 1: return MasteringPreset::RegionalBanda;
        case 2: return MasteringPreset::Norteno;
        case 3: return MasteringPreset::Sierreno;
        case 4: return MasteringPreset::Cumbia;
        case 5: return MasteringPreset::Balada;
        case 6: return MasteringPreset::RegionalModerno;
        default: return MasteringPreset::Neutral;
    }
}

codigo31::io::WavEncoding selected_encoding() {
    using codigo31::io::WavEncoding;
    switch (SendMessageW(g_format, CB_GETCURSEL, 0, 0)) {
        case 0: return WavEncoding::Pcm16;
        case 2: return WavEncoding::Pcm32;
        case 3: return WavEncoding::Float32;
        default: return WavEncoding::Pcm24;
    }
}

void start_render(HWND hwnd) {
    if (g_busy.exchange(true)) return;
    wchar_t input_text[32768]{};
    wchar_t output_text[32768]{};
    GetWindowTextW(g_source, input_text, static_cast<int>(std::size(input_text)));
    GetWindowTextW(g_output, output_text, static_cast<int>(std::size(output_text)));
    if (input_text[0] == L'\0' || output_text[0] == L'\0') {
        g_busy = false;
        MessageBoxW(hwnd, L"Selecciona el WAV de entrada y la ruta de salida.", L"CÓDIGO31 MASTERING PRO", MB_ICONINFORMATION);
        return;
    }

    const std::filesystem::path input_path(input_text);
    const std::filesystem::path output_path(output_text);
    const auto preset = selected_preset();
    const auto encoding = selected_encoding();
    EnableWindow(g_render, FALSE);
    set_status(L"Procesando audio... No cierres el programa.");
    SetWindowTextW(g_report, L"Render en curso. El tiempo depende de la duración y frecuencia de muestreo.");

    g_worker = std::thread([hwnd, input_path, output_path, preset, encoding]() {
        using namespace codigo31;
        using namespace codigo31::dsp;
        using namespace codigo31::io;
        std::wstring report;
        AudioBuffer input;
        WavError error{};
        if (!load_wav(input_path, input, error)) {
            report = L"No se pudo abrir el WAV: ";
            const char* message = wav_error_message(error);
            report += std::wstring(message, message + std::char_traits<char>::length(message));
        } else {
            AudioAnalysis before = AudioAnalyzer{}.analyze(input);
            AudioBuffer mastered;
            mastered.sample_rate = input.sample_rate;
            mastered.channels = input.channels;
            try {
                mastered.samples.resize(input.samples.size());
            } catch (...) {
                report = L"No hay memoria suficiente para procesar este archivo.";
            }
            if (report.empty()) {
                MasteringChain chain;
                if (!chain.prepare(input.sample_rate, input.channels, kBlockFrames)) {
                    report = L"No se pudo inicializar la cadena DSP.";
                } else {
                    chain.set_parameters(make_mastering_preset(preset));
                    AudioBuffer in_block{input.sample_rate, input.channels, {}};
                    AudioBuffer out_block{input.sample_rate, input.channels, {}};
                    const std::size_t total_frames = input.frame_count();
                    bool ok = true;
                    for (std::size_t offset = 0; offset < total_frames; offset += kBlockFrames) {
                        const std::size_t frames = std::min(kBlockFrames, total_frames - offset);
                        const std::size_t samples = frames * input.channels;
                        in_block.samples.resize(samples);
                        out_block.samples.resize(samples);
                        const auto first = input.samples.begin() + static_cast<std::ptrdiff_t>(offset * input.channels);
                        std::copy_n(first, samples, in_block.samples.begin());
                        if (!chain.process(in_block, out_block)) { ok = false; break; }
                        const auto destination = mastered.samples.begin() + static_cast<std::ptrdiff_t>(offset * input.channels);
                        std::copy(out_block.samples.begin(), out_block.samples.end(), destination);
                    }
                    if (!ok) {
                        report = L"El motor DSP informó un error durante el procesamiento.";
                    } else if (!write_wav(output_path, mastered, encoding, error,
                                encoding == WavEncoding::Float32 ? DitherMode::None : DitherMode::Tpdf)) {
                        const char* message = wav_error_message(error);
                        report = L"No se pudo guardar el master: ";
                        report += std::wstring(message, message + std::char_traits<char>::length(message));
                    } else {
                        const AudioAnalysis after = AudioAnalyzer{}.analyze(mastered);
                        wchar_t details[1024]{};
                        const wchar_t* format = encoding == WavEncoding::Pcm16 ? L"PCM 16-bit" :
                            encoding == WavEncoding::Pcm32 ? L"PCM 32-bit" :
                            encoding == WavEncoding::Float32 ? L"Float 32-bit" : L"PCM 24-bit";
                        swprintf_s(details, L"MASTER CREADO\r\n\r\nPreset: %s\r\nFormato: %s\r\nSample rate: %u Hz\r\nCanales: %u\r\nDuración: %.2f s\r\n\r\nANTES\r\nPeak: %.2f dBFS\r\nLUFS integrados: %.2f\r\n\r\nDESPUÉS\r\nPeak: %.2f dBFS\r\nLUFS integrados: %.2f\r\nTrue peak estimado: %.2f dBFS\r\n\r\nNota: el true peak mostrado es una estimación diagnóstica, no una medición certificada BS.1770.",
                            std::wstring(mastering_preset_name(preset), mastering_preset_name(preset) + std::char_traits<char>::length(mastering_preset_name(preset))).c_str(),
                            format, input.sample_rate, input.channels,
                            static_cast<double>(total_frames) / input.sample_rate,
                            before.sample_peak_dbfs, before.integrated_lufs,
                            after.sample_peak_dbfs, after.integrated_lufs, after.estimated_true_peak_dbfs);
                        report = details;
                    }
                }
            }
        }
        g_result = std::move(report);
        PostMessageW(hwnd, WM_RENDER_DONE, 0, 0);
    });
}

LRESULT CALLBACK window_proc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam) {
    switch (message) {
    case WM_CREATE: {
        g_window_brush = CreateSolidBrush(RGB(17, 19, 23));
        g_edit_brush = CreateSolidBrush(RGB(29, 32, 38));
        g_font = CreateFontW(-18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_title_font = CreateFontW(-29, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        add_label(hwnd, L"CÓDIGO31", 34, 24, 330, 42, 18, true);
        add_label(hwnd, L"MASTERING PRO  |  BLACK & GOLD EDITION", 36, 64, 520, 24);
        add_label(hwnd, L"MASTERING SESSION", 36, 122, 400, 28, 12, true);
        add_label(hwnd, L"WAV DE ENTRADA", 38, 172, 240, 22);
        g_source = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            38, 198, 700, 36, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_SOURCE)), nullptr, nullptr);
        HWND source_button = CreateWindowW(L"BUTTON", L"EXAMINAR", WS_CHILD | WS_VISIBLE,
            752, 198, 190, 36, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BROWSE_SOURCE)), nullptr, nullptr);
        add_label(hwnd, L"PRESET REGIONAL", 38, 260, 260, 22);
        g_preset = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
            38, 286, 420, 260, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_PRESET)), nullptr, nullptr);
        const wchar_t* presets[] = {L"Neutral", L"Regional Banda", L"Norteño", L"Sierreño", L"Cumbia", L"Balada", L"Regional Moderno"};
        for (const auto* p : presets) SendMessageW(g_preset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(p));
        SendMessageW(g_preset, CB_SETCURSEL, 6, 0);
        add_label(hwnd, L"FORMATO DE SALIDA", 500, 260, 260, 22);
        g_format = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST,
            500, 286, 260, 150, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_FORMAT)), nullptr, nullptr);
        const wchar_t* formats[] = {L"PCM 16-bit", L"PCM 24-bit", L"PCM 32-bit", L"Float 32-bit"};
        for (const auto* f : formats) SendMessageW(g_format, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(f));
        SendMessageW(g_format, CB_SETCURSEL, 1, 0);
        add_label(hwnd, L"GUARDAR MASTER EN", 38, 354, 260, 22);
        g_output = CreateWindowW(L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            38, 380, 700, 36, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_OUTPUT)), nullptr, nullptr);
        HWND output_button = CreateWindowW(L"BUTTON", L"CAMBIAR", WS_CHILD | WS_VISIBLE,
            752, 380, 190, 36, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BROWSE_OUTPUT)), nullptr, nullptr);
        g_render = CreateWindowW(L"BUTTON", L"RENDERIZAR MASTER", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            38, 452, 904, 54, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_RENDER)), nullptr, nullptr);
        add_label(hwnd, L"ESTADO DEL PROCESO", 38, 540, 300, 22);
        g_status = CreateWindowW(L"STATIC", L"Listo. Abre una mezcla WAV para comenzar.", WS_CHILD | WS_VISIBLE,
            38, 568, 904, 30, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_STATUS)), nullptr, nullptr);
        g_report = CreateWindowW(L"EDIT", L"Motor DSP CPU-first · EQ · dinámica multibanda · limitador true-peak · dither TPDF para PCM.",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
            38, 612, 904, 150, hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_REPORT)), nullptr, nullptr);
        for (HWND control : {g_source, source_button, g_preset, g_format, g_output, output_button, g_render, g_status, g_report})
            SendMessageW(control, WM_SETFONT, reinterpret_cast<WPARAM>(g_font), TRUE);
        SendMessageW(g_render, WM_SETFONT, reinterpret_cast<WPARAM>(g_title_font), TRUE);
        layout_controls(hwnd);
        return 0;
    }
    case WM_SIZE:
        layout_controls(hwnd);
        return 0;
    case WM_GETMINMAXINFO: {
        auto* limits = reinterpret_cast<MINMAXINFO*>(lparam);
        limits->ptMinTrackSize.x = 820;
        limits->ptMinTrackSize.y = 720;
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wparam);
        SetTextColor(dc, RGB(225, 190, 92));
        SetBkColor(dc, RGB(17, 19, 23));
        return reinterpret_cast<INT_PTR>(g_window_brush);
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wparam);
        SetTextColor(dc, RGB(242, 242, 242));
        SetBkColor(dc, RGB(29, 32, 38));
        return reinterpret_cast<INT_PTR>(g_edit_brush);
    }
    case WM_CTLCOLORLISTBOX: {
        HDC dc = reinterpret_cast<HDC>(wparam);
        SetTextColor(dc, RGB(242, 242, 242));
        SetBkColor(dc, RGB(29, 32, 38));
        return reinterpret_cast<INT_PTR>(g_edit_brush);
    }
    case WM_DRAWITEM: {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lparam);
        if (item && (item->CtlID == ID_BROWSE_SOURCE ||
                     item->CtlID == ID_BROWSE_OUTPUT ||
                     item->CtlID == ID_RENDER)) {
            draw_gold_button(*item);
            return TRUE;
        }
        break;
    }
    case WM_COMMAND:
        switch (LOWORD(wparam)) {
        case ID_BROWSE_SOURCE: browse_source(hwnd); return 0;
        case ID_BROWSE_OUTPUT: browse_output(hwnd); return 0;
        case ID_RENDER: start_render(hwnd); return 0;
        }
        break;
    case WM_RENDER_DONE:
        if (g_worker.joinable()) g_worker.join();
        SetWindowTextW(g_report, g_result.c_str());
        if (g_result.find(L"MASTER CREADO") == 0) {
            set_status(L"Exportación terminada correctamente.");
            MessageBoxW(hwnd, L"Tu master WAV está listo.", L"CÓDIGO31 MASTERING PRO", MB_ICONINFORMATION);
        } else {
            set_status(L"El proceso terminó con un error. Revisa el reporte.");
            MessageBoxW(hwnd, g_result.c_str(), L"No se pudo completar el mastering", MB_ICONERROR);
        }
        g_busy = false;
        EnableWindow(g_render, TRUE);
        if (g_close_when_done) DestroyWindow(hwnd);
        return 0;
    case WM_CLOSE:
        if (g_busy.load()) {
            g_close_when_done = true;
            set_status(L"El render terminará antes de cerrar la aplicación.");
            EnableWindow(hwnd, FALSE);
            return 0;
        }
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        if (g_title_font) DeleteObject(g_title_font);
        if (g_window_brush) DeleteObject(g_window_brush);
        if (g_edit_brush) DeleteObject(g_edit_brush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show_command) {
    const wchar_t* class_name = L"Codigo31MasteringProWindow";
    WNDCLASSW wc{};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = class_name;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    wc.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    if (!RegisterClassW(&wc)) return 1;

    HWND hwnd = CreateWindowExW(0, class_name, L"CÓDIGO31 MASTERING PRO",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1000, 820, nullptr, nullptr, instance, nullptr);
    if (!hwnd) return 2;
    ShowWindow(hwnd, show_command);
    UpdateWindow(hwnd);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
