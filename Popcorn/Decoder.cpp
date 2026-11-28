#include "Decoder.h"
#pragma comment(lib, "msimg32.lib")


bool AsBMP_Decoder::LoadBMP(const char* filename, int target_width, int target_height)
{
    /*ifstream file(filename, std::ios::binary);
    if (!file) {
        MessageBoxA(NULL, "Критическая ошибка: Файл BMP не найден!", "Ошибка", MB_OK | MB_ICONERROR);
        return false;
    }
    
    MyBITMAPFILEHEADER fileHeader;
    file.read(reinterpret_cast<char*>(&fileHeader), sizeof(MyBITMAPFILEHEADER));
    MyBITMAPINFOHEADER infoHeader;
  
    file.read(reinterpret_cast<char*>(&infoHeader), sizeof(MyBITMAPINFOHEADER));

    Width = infoHeader.biWidth;
    Height = infoHeader.biHeight;
    
    // Выделяем память под приватный вектор, заполняя его черным цветом AColor(0,0,0)
    Pixels.assign(Width * Height, AColor(0, 0, 0));

    // Переходим к физическому началу пикселей в файле
    file.seekg(fileHeader.bfOffBits, std::ios::beg);

    

    // Считаем отступ выравнивания строк по 4 байта
    int padding = (4 - (Width * 3) % 4) % 4;

    // Читаем строки снизу вверх (так устроен BMP формат)
    for (int y = Height - 1; y >= 0; --y) {
        for (int x = 0; x < Width; ++x) {
            unsigned char bgr[3];
            file.read(reinterpret_cast<char*>(bgr), 3);

            // Переворачиваем BGR в привычный RGB
            int index = y * Width + x;
            Pixels[index].R = bgr[2];
            Pixels[index].G = bgr[1];
            Pixels[index].B = bgr[0];
        }
        // Пропускаем мусорные байты выравнивания в конце строки файла
        file.seekg(padding, std::ios::cur);
    }
    file.close();
    */
    FILE* f = fopen(filename, "rb");
    //if (!f) return kFuzzDecodeFailed;
    // Определяем размер...
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    //if (sz <= 0) { fclose(f); return kFuzzDecodeFailed; }
    
    /*std::string debugMessage = "Ширина: " + std::to_string(Width) + ", Высота: " + std::to_string(Height) + "\n";
    char buf_2[128];
    wsprintfA(buf_2, "Ширина: %d\nВысота: %d", Width, Height);
    MessageBoxA(NULL, buf_2, "Данные BMP файла", MB_OK | MB_ICONINFORMATION);*/
    
    unsigned char* buf = new unsigned char[(size_t)sz + 1];
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    //if (rd != (size_t)sz) { delete[] buf; return kFuzzDecodeFailed; }
    buf[sz] = 0;  // NUL-terminator на случай, если где-то ожидается строка

    int rc = LoadBMP(buf, (size_t)sz, target_width, target_height);
    delete[] buf;
    return rc;
    
    
}
//------------------------------------------------------------------------------------------------------------
bool AsBMP_Decoder::LoadBMP(const unsigned char* data, size_t len, int target_width, int target_height)
{   
    // 1. Проверка буфера и magic number "BM"
    if (!data || len < sizeof(MyBITMAPFILEHEADER) + sizeof(MyBITMAPINFOHEADER)) {
        return false;
    }
    if (data[0] != 'B' || data[1] != 'M') {
        return false;
    }

    // 2. Читаем заголовки
    MyBITMAPFILEHEADER fileHeader;
    memcpy(&fileHeader, data, sizeof(fileHeader));

    MyBITMAPINFOHEADER infoHeader;
    memcpy(&infoHeader, data + sizeof(MyBITMAPFILEHEADER), sizeof(infoHeader));

    // 3. Проверка размеров исходного BMP
    int Width = infoHeader.biWidth;
    int Height = infoHeader.biHeight;
    if (Width <= 0 || Height <= 0) {
        return false;
    }

    // Защита от переполнения int и OOM при фаззинге
#ifdef FUZZING_BUILD
// Для фаззера: лимит ~4 Мп (хватит для любого спрайта и не убьёт RAM)
    const long long maxPixels = 2048LL * 2048LL;
#else
    // Для основной игры: лимит ~256 Мп (с запасом для любых текстур и спрайт-листов)
    const long long maxPixels = 16384LL * 16384LL;
#endif

    if (static_cast<long long>(Width) * static_cast<long long>(Height) > maxPixels) {
        return false;
    }

    // 4. Вычисляем целевые размеры для вывода в окно
    int displayWidth = (target_width > 0) ? target_width : Width;
    int displayHeight = (target_height > 0) ? target_height : Height;

    const int maxResizedSize = 2600;
    displayWidth = min(displayWidth, maxResizedSize);
    displayHeight = min(displayHeight, maxResizedSize);

    if (displayWidth <= 0 || displayHeight <= 0) {
        return false;
    }

    // 5. Проверяем, хватает ли байт в файле для чтения оригинального изображения
    size_t offBits = fileHeader.bfOffBits;
    int padding = (4 - (Width * 3) % 4) % 4;
    const size_t rowStride = static_cast<size_t>(Width) * 3 + static_cast<size_t>(padding);

    // Защита от целочисленного переполнения при расчете required
    if (offBits > len || (len - offBits) / rowStride < static_cast<size_t>(Height)) {
        return false;
    }

    // 6. Читаем оригинальные пиксели в вектор Pixels
    Pixels.assign(static_cast<size_t>(Width) * Height, AColor(0, 0, 0));
    const unsigned char* pixelsBase = data + offBits;

    for (int y = Height - 1; y >= 0; --y) {
        const unsigned char* row = pixelsBase + static_cast<size_t>(Height - 1 - y) * rowStride;
        for (int x = 0; x < Width; ++x) {
            const unsigned char* bgr = row + static_cast<size_t>(x) * 3;
            size_t index = static_cast<size_t>(y) * Width + x;

            Pixels[index].R = bgr[2];
            Pixels[index].G = bgr[1];
            Pixels[index].B = bgr[0];
        }
    }

    // 7. Настройка буфера Windows под целевые размеры (displayWidth / displayHeight)
    ZeroMemory(&Bmi, sizeof(::BITMAPINFO));
    Bmi.bmiHeader.biSize = sizeof(::BITMAPINFOHEADER);
    Bmi.bmiHeader.biWidth = displayWidth;
    Bmi.bmiHeader.biHeight = -displayHeight; // Отрицательная высота для top-down вывода
    Bmi.bmiHeader.biPlanes = 1;
    Bmi.bmiHeader.biBitCount = 32; // BGRA
    Bmi.bmiHeader.biCompression = BI_RGB;

    Windows_Buffer.resize(static_cast<size_t>(displayWidth) * displayHeight * 4);

    // 8. Масштабирование (Nearest Neighbor) из Pixels в Windows_Buffer
    for (int y = 0; y < displayHeight; ++y) {
        int orig_y = static_cast<int>((static_cast<long long>(y) * Height) / displayHeight);
        for (int x = 0; x < displayWidth; ++x) {
            int orig_x = static_cast<int>((static_cast<long long>(x) * Width) / displayWidth);

            size_t orig_index = static_cast<size_t>(orig_y) * Width + orig_x;
            size_t bufferIndex = (static_cast<size_t>(y) * displayWidth + x) * 4;

            Windows_Buffer[bufferIndex + 0] = Pixels[orig_index].B;
            Windows_Buffer[bufferIndex + 1] = Pixels[orig_index].G;
            Windows_Buffer[bufferIndex + 2] = Pixels[orig_index].R;
            Windows_Buffer[bufferIndex + 3] = 0;
        }
    }

    // 9. Освобождаем временный буфер и сохраняем итоговые размеры
    Pixels.clear();
    Pixels.shrink_to_fit();

    this->Width = displayWidth;
    this->Height = displayHeight;

    
    
    return true;
            


}
//------------------------------------------------------------------------------------------------------------
void AsBMP_Decoder::Draw(HDC hdc, int x_pos, int y_pos)
{
    if (Windows_Buffer.empty())
        return;
    // 1. Создаём временный контекст и битмап в памяти
    HDC mem_dc = CreateCompatibleDC(hdc);
    HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, Width, Height);
    HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp);

    // 2. Копируем наш массив пикселей BGRA в этот битмап
    SetDIBits(mem_dc, mem_bmp, 0, Height, Windows_Buffer.data(), &Bmi, DIB_RGB_COLORS);

    // 3. Рисуем с прозрачностью!
    // Указываем цвет, который нужно сделать прозрачным (цвет фона игры)
    COLORREF transparent_color = RGB(AsConfig::BG_Color.R, AsConfig::BG_Color.G, AsConfig::BG_Color.B);


    TransparentBlt(
        hdc,
        x_pos, y_pos, Width, Height,    // Куда и какого размера рисуем
        mem_dc,
        0, 0, Width, Height,            // Откуда берём пиксели
        transparent_color               // Этот цвет не будет нарисован (станет прозрачным)
    );
    // 4. Обязательно освобождаем временные ресурсы GDI, чтобы не было утечек!
    SelectObject(mem_dc, old_bmp);
    DeleteObject(mem_bmp);
    DeleteDC(mem_dc);
}

