#pragma once

#include <string>
#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

// 按 BPHS（Brihat Parashara Hora Shastra）第六章的 Parashari 体系计算十六分盘。
// 支持的划分：D1、D2、D3、D4、D7、D9、D10、D12、D16、D20、D24、D27、D30、D40、D45、D60。
class VargaCalculator {
public:
    struct DivisionInfo {
        int division = 1;
        std::string sanskritName;
        std::string topic;
    };

    static std::vector<DivisionInfo> supportedDivisions();
    static bool isSupported(int division);
    static std::string divisionName(int division);

    // division 不在支持列表时抛出异常。
    static VargaChart compute(const NatalChart& natal, int division);
};

}  // namespace jyotish
