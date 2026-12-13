#include "core/Nakshatra.h"

#include <cmath>
#include <cstdio>

#include "core/DateTimeUtils.h"

namespace jyotish {

namespace {

// 27 宿：梵名转写 + 中文宿名（括注二十八宿中的对应）。
// Vimshottari 主星按「计都、金星、太阳、月亮、火星、罗睺、木星、土星、水星」循环。
const NakshatraInfo kTable[Nakshatra::kCount] = {
    {0, "Ashwini", "阿湿毗尼（娄）", Planet::Ketu},
    {1, "Bharani", "婆罗尼（胃）", Planet::Venus},
    {2, "Krittika", "羯底迦（昴）", Planet::Sun},
    {3, "Rohini", "罗希尼（毕）", Planet::Moon},
    {4, "Mrigashira", "弥羯尸罗（觜）", Planet::Mars},
    {5, "Ardra", "阿哩怛罗（参）", Planet::Rahu},
    {6, "Punarvasu", "补奈婆苏（井）", Planet::Jupiter},
    {7, "Pushya", "补湿耶（鬼）", Planet::Saturn},
    {8, "Ashlesha", "阿湿离沙（柳）", Planet::Mercury},
    {9, "Magha", "摩伽（星）", Planet::Ketu},
    {10, "Purva Phalguni", "前婆罗求尼（张）", Planet::Venus},
    {11, "Uttara Phalguni", "后婆罗求尼（翼）", Planet::Sun},
    {12, "Hasta", "诃悉多（轸）", Planet::Moon},
    {13, "Chitra", "质多罗（角）", Planet::Mars},
    {14, "Swati", "娑婆底（亢）", Planet::Rahu},
    {15, "Vishakha", "毗沙佉（氐）", Planet::Jupiter},
    {16, "Anuradha", "阿奴罗陀（房）", Planet::Saturn},
    {17, "Jyeshtha", "逝瑟吒（心）", Planet::Mercury},
    {18, "Mula", "牟罗（尾）", Planet::Ketu},
    {19, "Purva Ashadha", "前阿沙陀（箕）", Planet::Venus},
    {20, "Uttara Ashadha", "后阿沙陀（斗）", Planet::Sun},
    {21, "Shravana", "室罗婆那（女）", Planet::Moon},
    {22, "Dhanishta", "檀尼逝吒（虚）", Planet::Mars},
    {23, "Shatabhisha", "娑多毗沙（危）", Planet::Rahu},
    {24, "Purva Bhadrapada", "前婆陀罗波陀（室）", Planet::Jupiter},
    {25, "Uttara Bhadrapada", "后婆陀罗波陀（壁）", Planet::Saturn},
    {26, "Revati", "罗婆底（奎）", Planet::Mercury},
};

int clampIndex(int index) {
    if (index < 0) return 0;
    if (index >= Nakshatra::kCount) return Nakshatra::kCount - 1;
    return index;
}

}  // namespace

const NakshatraInfo& Nakshatra::info(int index) {
    return kTable[clampIndex(index)];
}

int Nakshatra::indexOf(double siderealLongitude) {
    const double normalized = normalizeDegrees(siderealLongitude);
    const int index = static_cast<int>(std::floor(normalized / kSpan));
    return clampIndex(index % kCount);
}

int Nakshatra::padaOf(double siderealLongitude) {
    const double normalized = normalizeDegrees(siderealLongitude);
    const double within = std::fmod(normalized, kSpan);
    const int pada = static_cast<int>(std::floor(within / (kSpan / 4.0))) + 1;
    if (pada < 1) return 1;
    if (pada > 4) return 4;
    return pada;
}

double Nakshatra::fractionOf(double siderealLongitude) {
    const double normalized = normalizeDegrees(siderealLongitude);
    const int index = indexOf(normalized);
    const double within = normalized - index * kSpan;
    return within / kSpan;
}

std::string Nakshatra::label(int index) {
    const NakshatraInfo& item = info(index);
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%02d %s", item.index + 1, item.sanskrit);
    return std::string(buffer);
}

Planet Nakshatra::lordOf(int index) {
    return info(index).lord;
}

}  // namespace jyotish
