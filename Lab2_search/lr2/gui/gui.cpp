// «Дом поколений» — окно для ЛР-2.
// Этажи — диапазоны гистограммы по возрасту, жильцы — люди, лифт ищет этаж бинарным поиском.
// Сборка (MinGW):
//     g++ -O2 -std=c++14 gui.cpp -o gui.exe -mwindows -lgdi32
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX        // иначе windows.h сделает max макросом и сломает std::max в дереве
#endif
#include <windows.h>
#ifndef CLEARTYPE_QUALITY
#define CLEARTYPE_QUALITY 5
#endif
#include <string>
#include <vector>
#include "houseModel.h"

// ---------- размеры окна ----------
const int CLIENT_W = 1120;
const int CLIENT_H = 720;
const int CANVAS_W = 740;                  // левая часть — рисунок, правая — кнопки
const int GROUND_Y = CLIENT_H - 70;
const int HOUSE_X0 = 170;
const int HOUSE_X1 = 560;
const int SHAFT_X0 = 495;                  // шахта лифта — правая часть дома
const int FLOORS_TOP = 150;

// ---------- цвета ----------
const COLORREF C_SKY      = RGB(238, 243, 248);
const COLORREF C_GROUND   = RGB(217, 210, 195);
const COLORREF C_GRASS    = RGB(122, 163, 90);
const COLORREF C_WALL_A   = RGB(243, 230, 207);
const COLORREF C_WALL_B   = RGB(236, 220, 192);
const COLORREF C_WALL_HL  = RGB(255, 244, 214);
const COLORREF C_SLAB     = RGB(160, 140, 112);
const COLORREF C_ROOF     = RGB(140, 74, 58);
const COLORREF C_WIN_ON   = RGB(242, 182, 50);
const COLORREF C_WIN_OFF  = RGB(201, 214, 227);
const COLORREF C_WIN_EDGE = RGB(120, 100, 70);
const COLORREF C_SHAFT    = RGB(216, 208, 192);
const COLORREF C_RANGE    = RGB(190, 214, 240);
const COLORREF C_CAB      = RGB(42, 120, 214);
const COLORREF C_TEXT     = RGB(40, 40, 40);
const COLORREF C_MUTED    = RGB(110, 110, 110);
const COLORREF C_GOOD     = RGB(0, 131, 0);
const COLORREF C_BAD      = RGB(190, 60, 40);

// ---------- элементы управления ----------
enum {
    ID_BOUNDS = 101, ID_COUNT, ID_DICT, ID_SPLIT, ID_SPEED,
    ID_NEW, ID_STEP, ID_PLAY, ID_ALL,
    ID_NAME, ID_YEAR, ID_ADD,
    ID_VERIFY, ID_COMPARE, ID_LOG
};
const UINT_PTR TIMER_ID = 1;

HWND gWindow, gBounds, gCount, gDict, gSplit, gSpeed, gPlay, gName, gYear, gLog;
HFONT gFont, gFontBold, gFontTitle, gFontSmall;
HouseModel gModel;
bool gPlaying = false;
int gStep = -1;                 // какой шаг лифта сейчас показываем; -1 — жилец у двери
std::wstring gStatus = L"Нажмите «Новый дом», затем «Пуск» или «Шаг».";

// ---------- строки ----------
std::wstring ToW(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(len, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], len);
    w.resize(len - 1);
    return w;
}

std::string ToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string s(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, &s[0], len, nullptr, nullptr);
    s.resize(len - 1);
    return s;
}

std::wstring Num(long long x) {                 // свой to_wstring: у старых MinGW его может не быть
    if (x == 0) return L"0";
    bool neg = x < 0;
    if (neg) x = -x;
    std::wstring r;
    while (x > 0) { r.insert(r.begin(), (wchar_t)(L'0' + x % 10)); x /= 10; }
    return neg ? L"-" + r : r;
}

std::wstring Ms(double ms) {                    // 12.3 мс
    long long tenths = (long long)(ms * 10 + 0.5);
    return Num(tenths / 10) + L"." + Num(tenths % 10) + L" мс";
}

std::wstring GetText(HWND h) {
    int len = GetWindowTextLengthW(h);
    std::wstring s(len + 1, L'\0');
    GetWindowTextW(h, &s[0], len + 1);
    s.resize(len);
    return s;
}

// "0 18 30, 45" -> числа; false, если встретилось что-то кроме цифр, пробелов и запятых
bool ParseInts(const std::wstring& s, std::vector<int>& out) {
    out.clear();
    long long cur = 0;
    bool inNumber = false;
    for (size_t i = 0; i <= s.size(); i++) {
        wchar_t c = (i < s.size()) ? s[i] : L' ';
        if (c >= L'0' && c <= L'9') {
            cur = cur * 10 + (c - L'0');
            if (cur > 100000) return false;
            inNumber = true;
        } else if (c == L' ' || c == L',' || c == L';' || c == L'\t') {
            if (inNumber) out.push_back((int)cur);
            cur = 0;
            inNumber = false;
        } else {
            return false;
        }
    }
    return true;
}

std::wstring PersonText(const Person& p) {
    return ToW(p.GetFIO()) + L", " + Num(p.GetBirthYear()) + L" г.р., " + Num(p.GetAge(CURRENT_YEAR)) + L" лет";
}

std::wstring FloorName(int floor) {
    return L"[" + Num(gModel.GetBound(floor)) + L", " + Num(gModel.GetBound(floor + 1)) + L")";
}

// ---------- журнал ----------
void Log(const std::wstring& line) {
    int count = (int)SendMessageW(gLog, LB_GETCOUNT, 0, 0);
    if (count > 500) SendMessageW(gLog, LB_DELETESTRING, 0, 0);
    int idx = (int)SendMessageW(gLog, LB_ADDSTRING, 0, (LPARAM)line.c_str());
    SendMessageW(gLog, LB_SETTOPINDEX, idx, 0);
}

void Redraw() {
    RECT r = {0, 0, CANVAS_W, CLIENT_H};
    InvalidateRect(gWindow, &r, FALSE);
}

// ---------- рисование ----------
void FillRectColor(HDC dc, int x0, int y0, int x1, int y1, COLORREF c) {
    RECT r = {x0, y0, x1, y1};
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

void FrameRectColor(HDC dc, int x0, int y0, int x1, int y1, COLORREF c, int width) {
    HPEN pen = CreatePen(PS_SOLID, width, c);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Rectangle(dc, x0, y0, x1, y1);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void Line(HDC dc, int x0, int y0, int x1, int y1, COLORREF c, int width) {
    HPEN pen = CreatePen(PS_SOLID, width, c);
    HGDIOBJ old = SelectObject(dc, pen);
    MoveToEx(dc, x0, y0, nullptr);
    LineTo(dc, x1, y1);
    SelectObject(dc, old);
    DeleteObject(pen);
}

void Text(HDC dc, int x, int y, const std::wstring& s, HFONT font, COLORREF c, UINT align = TA_LEFT) {
    HGDIOBJ old = SelectObject(dc, font);
    SetTextColor(dc, c);
    SetTextAlign(dc, align | TA_TOP);
    TextOutW(dc, x, y, s.c_str(), (int)s.size());
    SelectObject(dc, old);
}

void Ellipse2(HDC dc, int x0, int y0, int x1, int y1, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    HGDIOBJ oldB = SelectObject(dc, b);
    HGDIOBJ oldP = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, x0, y0, x1, y1);
    SelectObject(dc, oldP);
    SelectObject(dc, oldB);
    DeleteObject(b);
}

void DrawPersonFigure(HDC dc, int x, int groundY, COLORREF c) {   // человечек: голова + туловище
    Ellipse2(dc, x - 8, groundY - 52, x + 8, groundY - 36, c);
    FillRectColor(dc, x - 9, groundY - 34, x + 9, groundY - 12, c);
    FillRectColor(dc, x - 8, groundY - 12, x - 2, groundY, c);
    FillRectColor(dc, x + 2, groundY - 12, x + 8, groundY, c);
}

int FloorHeight() {
    int floors = gModel.GetFloorCount();
    if (floors <= 0) return 60;
    int h = (GROUND_Y - FLOORS_TOP) / floors;
    return h > 90 ? 90 : h;
}

int SlabY(int boundIndex) {                     // граница k — перекрытие под этажом k
    return GROUND_Y - boundIndex * FloorHeight();
}

void DrawScene(HDC dc) {
    FillRectColor(dc, 0, 0, CANVAS_W, CLIENT_H, C_SKY);
    FillRectColor(dc, 0, GROUND_Y, CANVAS_W, CLIENT_H, C_GROUND);
    Line(dc, 0, GROUND_Y, CANVAS_W, GROUND_Y, C_GRASS, 4);
    SetBkMode(dc, TRANSPARENT);

    Text(dc, 20, 14, L"Дом поколений", gFontTitle, C_TEXT);
    Text(dc, 20, 48, L"этажи — диапазоны возраста, лифт ищет этаж бинарным поиском", gFontSmall, C_MUTED);
    Text(dc, 20, 74, gStatus, gFont, C_TEXT);

    int floors = gModel.GetFloorCount();
    if (floors <= 0) return;
    int fh = FloorHeight();
    int houseTop = SlabY(floors);

    // крыша
    POINT roof[3] = { {HOUSE_X0 - 14, houseTop}, {(HOUSE_X0 + HOUSE_X1) / 2, houseTop - 60}, {HOUSE_X1 + 14, houseTop} };
    HBRUSH roofBrush = CreateSolidBrush(C_ROOF);
    HGDIOBJ oldB = SelectObject(dc, roofBrush);
    HGDIOBJ oldP = SelectObject(dc, GetStockObject(NULL_PEN));
    Polygon(dc, roof, 3);
    SelectObject(dc, oldP);
    SelectObject(dc, oldB);
    DeleteObject(roofBrush);

    // сколько окон на этаже и масштаб, если жильцов больше, чем окон
    int rows = fh >= 70 ? 2 : 1;
    const int cols = 8;
    int capacity = rows * cols;
    int maxCount = 0;
    for (int f = 0; f < floors; f++) {
        if (gModel.GetResidents(f) > maxCount) maxCount = gModel.GetResidents(f);
    }

    for (int f = 0; f < floors; f++) {
        int y1 = SlabY(f), y0 = SlabY(f + 1);
        COLORREF wall = (f % 2 == 0) ? C_WALL_A : C_WALL_B;
        if (f == gModel.GetLastBin() && !gModel.HasCurrent()) wall = C_WALL_HL;
        FillRectColor(dc, HOUSE_X0, y0, SHAFT_X0, y1, wall);

        // окна
        int count = gModel.GetResidents(f);
        int lit = count;
        if (maxCount > capacity) {
            lit = (int)((long long)count * capacity / maxCount);
            if (count > 0 && lit == 0) lit = 1;
        }
        int gap = 6;
        int areaW = SHAFT_X0 - HOUSE_X0 - 2 * gap;
        int ww = (areaW - (cols - 1) * gap) / cols;
        int wh = (fh - (rows + 1) * gap) / rows;
        if (wh > 28) wh = 28;
        int top = y0 + (fh - (rows * wh + (rows - 1) * gap)) / 2;
        for (int r = 0; r < rows; r++) {
            for (int c = 0; c < cols; c++) {
                int i = r * cols + c;
                int x = HOUSE_X0 + gap + c * (ww + gap);
                int y = top + r * (wh + gap);
                FillRectColor(dc, x, y, x + ww, y + wh, i < lit ? C_WIN_ON : C_WIN_OFF);
                FrameRectColor(dc, x, y, x + ww + 1, y + wh + 1, C_WIN_EDGE, 1);
            }
        }

        // подписи этажа слева
        Text(dc, HOUSE_X0 - 12, y0 + fh / 2 - 20, FloorName(f), gFontBold, C_TEXT, TA_RIGHT);
        Text(dc, HOUSE_X0 - 12, y0 + fh / 2 + 1, Num(count) + L" чел.", gFont, C_MUTED, TA_RIGHT);
    }

    // шахта лифта и диапазон поиска
    FillRectColor(dc, SHAFT_X0, houseTop, HOUSE_X1, GROUND_Y, C_SHAFT);
    const std::vector<LiftStep>& steps = gModel.GetSteps();
    bool showLift = gModel.HasCurrent() && gStep >= 0 && gStep < (int)steps.size();
    if (showLift) {
        const LiftStep& s = steps[gStep];
        int topIdx = s.hi - 1 > floors ? floors : s.hi - 1;
        int yTop = SlabY(topIdx), yBottom = SlabY(s.lo);
        if (yBottom - yTop < 6) { yTop -= 3; yBottom += 3; }
        FillRectColor(dc, SHAFT_X0 + 4, yTop, HOUSE_X1 - 4, yBottom, C_RANGE);
    }

    // перекрытия и значения границ справа
    for (int k = 0; k <= floors; k++) {
        int y = SlabY(k);
        Line(dc, HOUSE_X0, y, HOUSE_X1, y, C_SLAB, 2);
        bool active = showLift && steps[gStep].mid == k;
        Text(dc, HOUSE_X1 + 22, y - 10, Num(gModel.GetBound(k)), active ? gFontBold : gFont, active ? C_CAB : C_MUTED);
    }
    FrameRectColor(dc, HOUSE_X0, houseTop, HOUSE_X1, GROUND_Y + 1, C_SLAB, 2);
    Line(dc, SHAFT_X0, houseTop, SHAFT_X0, GROUND_Y, C_SLAB, 2);

    // кабина лифта
    int cabY = GROUND_Y - 30;
    if (showLift) cabY = SlabY(steps[gStep].mid) - 15;
    else if (gModel.HasCurrent() && gModel.GetCurrentBin() >= 0 && gStep >= (int)steps.size())
        cabY = SlabY(gModel.GetCurrentBin()) - fh / 2 - 15;          // приехал: середина этажа
    FillRectColor(dc, SHAFT_X0 + 12, cabY, HOUSE_X1 - 12, cabY + 30, C_CAB);
    if (gModel.HasCurrent() && gModel.GetCurrentBin() >= 0) {
        std::wstring initial = ToW(gModel.GetCurrent().GetLastName()).substr(0, 1);
        Text(dc, (SHAFT_X0 + HOUSE_X1) / 2, cabY + 5, initial, gFontBold, RGB(255, 255, 255), TA_CENTER);
    }
    if (showLift) {
        const LiftStep& s = steps[gStep];
        int age = gModel.GetCurrent().GetAge(CURRENT_YEAR);
        int qy = SlabY(s.mid) - 20;
        Text(dc, HOUSE_X1 + 64, qy, Num(s.bound) + L" ≤ " + Num(age) + L" ?", gFontBold, C_CAB);
        Text(dc, HOUSE_X1 + 64, qy + 20, s.goRight ? L"да → выше" : L"нет → ниже", gFont, C_CAB);
    }

    // жилец у двери и очередь
    if (gModel.HasCurrent()) {
        bool outside = gModel.GetCurrentBin() < 0;
        int px = outside ? 34 : 60;            // левее подписей этажей
        DrawPersonFigure(dc, px, GROUND_Y, outside ? C_BAD : C_CAB);
        Text(dc, px, GROUND_Y + 8, ToW(gModel.GetCurrent().GetLastName()), gFontSmall, C_TEXT, TA_CENTER);
        Text(dc, px, GROUND_Y + 26, Num(gModel.GetCurrent().GetAge(CURRENT_YEAR)) + L" лет", gFontSmall, C_MUTED, TA_CENTER);
    }
    std::wstring bottom = L"В очереди: " + Num(gModel.GetWaitingCount())
                        + L"    Заселено: " + Num(gModel.GetSettledCount())
                        + L"    Не подошли по возрасту: " + Num(gModel.GetOutside());
    if (maxCount > capacity) {
        bottom += L"    (1 окно ≈ " + Num((maxCount + capacity - 1) / capacity) + L" чел.)";
    }
    Text(dc, 20, CLIENT_H - 26, bottom, gFont, C_TEXT);
}

// ---------- действия ----------
int SpeedMs() {
    int i = (int)SendMessageW(gSpeed, CB_GETCURSEL, 0, 0);
    return i == 0 ? 900 : (i == 1 ? 400 : 120);
}

void StopPlaying() {
    if (gPlaying) KillTimer(gWindow, TIMER_ID);
    gPlaying = false;
    SetWindowTextW(gPlay, L"Пуск");
}

// Один «тик» анимации: новый жилец у двери -> шаги лифта -> заселение.
void Tick() {
    if (!gModel.HasCurrent()) {
        if (!gModel.TakeNext()) {
            StopPlaying();
            gStatus = L"Все заселены. Можно нажать «Проверить».";
            Redraw();
            return;
        }
        gStep = -1;
        gStatus = L"У двери: " + PersonText(gModel.GetCurrent());
        Log(gStatus);
        if (gModel.GetCurrentBin() < 0) gStatus += L" — не подходит ни на один этаж";
        Redraw();
        return;
    }
    const std::vector<LiftStep>& steps = gModel.GetSteps();
    if (gStep + 1 < (int)steps.size()) {
        gStep++;
        const LiftStep& s = steps[gStep];
        gStatus = L"Шаг " + Num(gStep + 1) + L": отрезок [" + Num(s.lo) + L", " + Num(s.hi)
                + L"), проверяем границу " + Num(s.bound) + (s.goRight ? L" — едем выше" : L" — едем ниже");
        Log(L"   " + gStatus);
        Redraw();
        return;
    }
    if (gStep < (int)steps.size()) {          // показать, где остановился лифт
        gStep = (int)steps.size();
        if (gModel.GetCurrentBin() >= 0) {
            gStatus = L"Лифт приехал: этаж " + FloorName(gModel.GetCurrentBin()) + L", шагов: " + Num((long long)steps.size());
            Log(L"   " + gStatus);
            Redraw();
            return;
        }
    }
    int bin = gModel.GetCurrentBin();
    gModel.Commit();
    gStatus = bin >= 0 ? L"Заселён на этаж " + FloorName(bin) : std::wstring(L"Не подошёл по возрасту — остаётся на улице");
    Log(L"   " + gStatus);
    Redraw();
}

void NewHouse() {
    StopPlaying();
    std::vector<int> b;
    if (!ParseInts(GetText(gBounds), b)) {
        MessageBoxW(gWindow, L"Границы: только целые числа через пробел, например 0 18 30 60 101", L"Ошибка", MB_ICONWARNING);
        return;
    }
    std::vector<int> n;
    if (!ParseInts(GetText(gCount), n) || n.size() != 1 || n[0] > 100000) {
        MessageBoxW(gWindow, L"Количество людей: одно число от 0 до 100000", L"Ошибка", MB_ICONWARNING);
        return;
    }
    bool tree = SendMessageW(gDict, CB_GETCURSEL, 0, 0) == 1;
    int split = (int)SendMessageW(gSplit, CB_GETCURSEL, 0, 0);
    int left = split == 1 ? 618 : 1, right = split == 1 ? 382 : (split == 2 ? 3 : 1);

    std::string err = gModel.Configure(b.empty() ? nullptr : &b[0], (int)b.size(), tree, left, right);
    if (!err.empty()) {
        MessageBoxW(gWindow, ToW(err).c_str(), L"Ошибка", MB_ICONWARNING);
        return;
    }
    gModel.GeneratePeople(n[0], GetTickCount());
    gStep = -1;
    gStatus = L"Новый дом: " + Num(gModel.GetFloorCount()) + L" этажей, в очереди " + Num(n[0])
            + L" чел. Словарь: " + (tree ? L"AVL-дерево" : L"хеш-таблица") + L".";
    SendMessageW(gLog, LB_RESETCONTENT, 0, 0);
    Log(gStatus);
    Redraw();
}

bool HouseReady() {
    if (gModel.GetBoundCount() >= 2) return true;
    MessageBoxW(gWindow, L"Сначала нажмите «Новый дом».", L"Дом поколений", MB_ICONINFORMATION);
    return false;
}

void AddManual() {
    if (!HouseReady()) return;
    std::wstring name = GetText(gName);
    std::vector<int> year;
    if (name.empty() || !ParseInts(GetText(gYear), year) || year.size() != 1
        || year[0] < 1900 || year[0] > CURRENT_YEAR) {
        MessageBoxW(gWindow, L"Введите фамилию и год рождения от 1900 до 2026.", L"Ошибка", MB_ICONWARNING);
        return;
    }
    gModel.AddPerson(Person("", "", ToUtf8(name), year[0]));
    Log(L"В очередь добавлен: " + name + L", " + Num(year[0]) + L" г.р.");
    SetWindowTextW(gName, L"");
    Redraw();
}

void Verify() {
    if (!HouseReady()) return;
    bool ok = gModel.Verify();
    std::wstring msg = ok ? L"Проверка пройдена: гистограмма совпадает с подсчётом перебором ("
                            + Num(gModel.GetSettledCount()) + L" чел.)."
                          : L"ОШИБКА: гистограмма не совпадает с подсчётом перебором!";
    Log(msg);
    MessageBoxW(gWindow, msg.c_str(), L"Проверка", ok ? MB_ICONINFORMATION : MB_ICONERROR);
}

void Compare() {
    if (!HouseReady()) return;
    const int N = 200000;
    SetCursor(LoadCursor(nullptr, IDC_WAIT));
    double hashMs = 0, treeMs = 0;
    gModel.Compare(N, hashMs, treeMs);
    std::wstring msg = L"Гистограмма на " + Num(N) + L" случайных людях:\n\n"
                       L"хеш-таблица:  " + Ms(hashMs) + L"\nAVL-дерево:  " + Ms(treeMs)
                       + L"\n\nПолные замеры по всем структурам — программа bench.exe.";
    Log(L"Сравнение на " + Num(N) + L" чел.: хеш " + Ms(hashMs) + L", AVL " + Ms(treeMs));
    MessageBoxW(gWindow, msg.c_str(), L"Хеш-таблица или дерево", MB_ICONINFORMATION);
}

// ---------- создание окна ----------
HWND MakeControl(const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h, int id) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h,
                             gWindow, (HMENU)(INT_PTR)id, GetModuleHandleW(nullptr), nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)gFont, TRUE);
    return c;
}

HWND MakeLabel(const wchar_t* text, int x, int y, int w) {
    return MakeControl(L"STATIC", text, 0, x, y, w, 20, 0);
}

HWND MakeCombo(int x, int y, int w, int id, const wchar_t* const* items, int count, int selected) {
    HWND c = MakeControl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, x, y, w, 200, id);
    for (int i = 0; i < count; i++) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)items[i]);
    SendMessageW(c, CB_SETCURSEL, selected, 0);
    return c;
}

void CreateControls() {
    const int x = CANVAS_W + 20, w = CLIENT_W - CANVAS_W - 40, half = (w - 10) / 2;
    int y = 16;

    MakeLabel(L"Границы этажей (возраст):", x, y, w);            y += 22;
    gBounds = MakeControl(L"EDIT", L"0 18 30 45 60 75 101", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, x, y, w, 26, ID_BOUNDS); y += 34;

    MakeLabel(L"Сколько людей сгенерировать:", x, y, w);         y += 22;
    gCount = MakeControl(L"EDIT", L"30", WS_BORDER | ES_NUMBER | WS_TABSTOP, x, y, half, 26, ID_COUNT); y += 34;

    const wchar_t* dicts[] = {L"Хеш-таблица", L"AVL-дерево"};
    const wchar_t* splits[] = {L"Пополам (1:1)", L"Золотое сечение (618:382)", L"Пропорция 1:3"};
    const wchar_t* speeds[] = {L"Медленно", L"Средне", L"Быстро"};
    MakeLabel(L"Словарь для счётчиков:", x, y, w);               y += 22;
    gDict = MakeCombo(x, y, w, ID_DICT, dicts, 2, 0);             y += 34;
    MakeLabel(L"Лифт (деление в бинарном поиске):", x, y, w);    y += 22;
    gSplit = MakeCombo(x, y, w, ID_SPLIT, splits, 3, 0);          y += 34;
    MakeLabel(L"Скорость анимации:", x, y, w);                   y += 22;
    gSpeed = MakeCombo(x, y, w, ID_SPEED, speeds, 3, 1);          y += 40;

    MakeControl(L"BUTTON", L"Новый дом", BS_PUSHBUTTON | WS_TABSTOP, x, y, w, 30, ID_NEW);           y += 38;
    gPlay = MakeControl(L"BUTTON", L"Пуск", BS_PUSHBUTTON | WS_TABSTOP, x, y, half, 30, ID_PLAY);
    MakeControl(L"BUTTON", L"Шаг", BS_PUSHBUTTON | WS_TABSTOP, x + half + 10, y, half, 30, ID_STEP); y += 38;
    MakeControl(L"BUTTON", L"Заселить всех сразу", BS_PUSHBUTTON | WS_TABSTOP, x, y, w, 30, ID_ALL);  y += 46;

    MakeLabel(L"Добавить человека вручную:", x, y, w);           y += 22;
    gName = MakeControl(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, x, y, half, 26, ID_NAME);
    gYear = MakeControl(L"EDIT", L"", WS_BORDER | ES_NUMBER | WS_TABSTOP, x + half + 10, y, half, 26, ID_YEAR); y += 30;
    MakeLabel(L"фамилия", x, y, half);
    MakeLabel(L"год рождения", x + half + 10, y, half);           y += 22;
    MakeControl(L"BUTTON", L"В очередь", BS_PUSHBUTTON | WS_TABSTOP, x, y, w, 28, ID_ADD);           y += 42;

    MakeControl(L"BUTTON", L"Проверить", BS_PUSHBUTTON | WS_TABSTOP, x, y, half, 30, ID_VERIFY);
    MakeControl(L"BUTTON", L"Хеш или дерево?", BS_PUSHBUTTON | WS_TABSTOP, x + half + 10, y, half, 30, ID_COMPARE); y += 40;

    gLog = MakeControl(L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_NOINTEGRALHEIGHT | LBS_NOSEL,
                       x, y, w, CLIENT_H - y - 16, ID_LOG);
}

HFONT MakeFont(int size, int weight) {
    return CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        gWindow = hwnd;
        gFont = MakeFont(15, FW_NORMAL);
        gFontBold = MakeFont(15, FW_BOLD);
        gFontSmall = MakeFont(13, FW_NORMAL);
        gFontTitle = MakeFont(26, FW_BOLD);
        CreateControls();
        NewHouse();
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_NEW:  NewHouse(); break;
        case ID_STEP: if (HouseReady()) { StopPlaying(); Tick(); } break;
        case ID_PLAY:
            if (!HouseReady()) break;
            if (gPlaying) {
                StopPlaying();
            } else {
                gPlaying = true;
                SetWindowTextW(gPlay, L"Пауза");
                SetTimer(hwnd, TIMER_ID, SpeedMs(), nullptr);
            }
            break;
        case ID_ALL:
            if (!HouseReady()) break;
            StopPlaying();
            gModel.SettleAll();
            gStep = -1;
            gStatus = L"Все заселены сразу, без анимации.";
            Log(gStatus);
            Redraw();
            break;
        case ID_SPEED:
            if (HIWORD(wParam) == CBN_SELCHANGE && gPlaying) SetTimer(hwnd, TIMER_ID, SpeedMs(), nullptr);
            break;
        case ID_ADD:     AddManual(); break;
        case ID_VERIFY:  Verify(); break;
        case ID_COMPARE: Compare(); break;
        }
        return 0;

    case WM_TIMER:
        if (wParam == TIMER_ID) Tick();
        return 0;

    case WM_CTLCOLORSTATIC: {                          // подписи на фоне окна без серых прямоугольников
        HDC dc = (HDC)wParam;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, C_TEXT);
        return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    }

    case WM_ERASEBKGND:
        return 1;                                       // фон рисуем сами — без мерцания

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        // правая панель — системный цвет
        RECT panel = {CANVAS_W, 0, CLIENT_W, CLIENT_H};
        FillRect(dc, &panel, GetSysColorBrush(COLOR_BTNFACE));
        // рисунок — в памяти, потом одним куском на экран (двойная буферизация)
        HDC mem = CreateCompatibleDC(dc);
        HBITMAP bmp = CreateCompatibleBitmap(dc, CANVAS_W, CLIENT_H);
        HGDIOBJ old = SelectObject(mem, bmp);
        DrawScene(mem);
        BitBlt(dc, 0, 0, CANVAS_W, CLIENT_H, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        StopPlaying();
        DeleteObject(gFont);
        DeleteObject(gFontBold);
        DeleteObject(gFontSmall);
        DeleteObject(gFontTitle);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszClassName = L"GenerationsHouse";
    RegisterClassW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = {0, 0, CLIENT_W, CLIENT_H};
    AdjustWindowRect(&r, style, FALSE);
    HWND hwnd = CreateWindowW(L"GenerationsHouse", L"ЛР-2 · Дом поколений (гистограмма)", style,
                              CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                              nullptr, nullptr, instance, nullptr);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0)) {
        if (!IsDialogMessageW(hwnd, &m)) {      // Tab между полями
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    }
    return 0;
}
