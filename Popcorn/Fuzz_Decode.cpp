#include "Fuzz_Decode.h"

#include "Decoder.h"   // путь подставить под проект
// Заглушка конструктора AColor для проекта фаззера
AColor::AColor(unsigned char r, unsigned char g, unsigned char b)
    : R(r), G(g), B(b)
{
   
}
// Добавляем заглушку для статической константы BG_Color
const AColor AsConfig::BG_Color(15, 63, 31);

int BmpFuzzDecode(const unsigned char* data, size_t len) {
    if (data == nullptr) {
        return (len == 0) ? kFuzzOk : kFuzzNullPointer;
    }
    if (len > kMaxFuzzInputBytes) {
        return kFuzzTooLarge;
    }

    // Проверка magic number: BMP начинается с 'B' 'M'
    if (len < 2 || data[0] != 'B' || data[1] != 'M') {
        return kFuzzBadHeader;
    }

    AsBMP_Decoder decoder;
    bool ok = decoder.LoadBMP(data, len, 500, 500);
    return ok ? kFuzzOk : kFuzzDecodeFailed;
}

// libFuzzer-совместимая точка входа.
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    BmpFuzzDecode(data, size);
    return 0; // Всегда возвращаем 0, чтобы фаззер сохранял интересные пути выполнения
}
