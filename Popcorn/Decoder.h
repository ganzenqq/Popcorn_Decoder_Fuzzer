#pragma once
#include "Config.h"
//#include "Fuzz_Decode.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include <string>
using namespace std;

class AsBMP_Decoder
{
private:
#pragma pack(push, 1)
    struct MyBITMAPFILEHEADER {
        uint16_t bfType;        // Тип файла (должно быть "BM")
        uint32_t bfSize;        // Размер файла в байтах
        uint16_t bfReserved1;   // Зарезервировано (обязательно должно быть 0)
        uint16_t bfReserved2;   // Зарезервировано (обязательно должно быть 0)
        uint32_t bfOffBits;     // Смещение от начала файла до данных изображения
    };
#pragma pack(pop)

    // Определение структуры BITMAPINFOHEADER
#pragma pack(push, 1)
    struct MyBITMAPINFOHEADER {
        uint32_t biSize;        // Размер данной структуры в байтах
        int32_t  biWidth;       // Ширина изображения в пикселях
        int32_t  biHeight;      // Высота изображения в пикселях
        uint16_t biPlanes;      // Число цветовых планов (должно быть 1)
        uint16_t biBitCount;    // Количество бит на пиксель
        uint32_t biCompression; // Тип сжатия (0 - без сжатия)
        uint32_t biSizeImage;   // Размер изображения в байтах
        int32_t  biXPelsPerMeter; // Горизонтальное разрешение в пикселях на метр
        int32_t  biYPelsPerMeter; // Вертикальное разрешение в пикселях на метр
        uint32_t biClrUsed;     // Количество используемых цветов в палитре
        uint32_t biClrImportant;// Количество важных цветов в палитре
    };
#pragma pack(pop)
    
    vector<AColor> Pixels;
    vector<unsigned char> Windows_Buffer;
    

    ::BITMAPINFO Bmi;
public:
    
    bool LoadBMP(const char* filename, int target_width, int target_height);
    bool LoadBMP(const unsigned char* data, size_t len, int target_width, int target_height);
    void Draw(HDC hdc, int x_pos, int y_pos);
    int Width = 2500;
    int Height = 2500;
};


