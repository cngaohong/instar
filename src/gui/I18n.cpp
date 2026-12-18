#include "I18n.h"

#include "core/Pinyin.h"
#include "core/PlaceDatabase.h"

#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QTreeWidget>
#include <QWidget>

namespace {

using Lang = I18n::Language;

struct Entry {
    const char* zh;
    const char* en;
    const char* sa;  // 梵文（天城体）
};

// 覆盖菜单、页签、表头、按钮与主要提示语。未列出的文案保持原文，
// 不影响计算与交互；新增文案时在此补一行即可。
const Entry kEntries[] = {
    // 程序与通用
    {"Jyotish Studio", "instar", "instar"},
    {"instar 印星 · 吠陀占星工作台", "instar · Vedic Astrology Studio", "instar · वैदिक ज्योतिष"},
    {"印星", "instar", "instar"},
    {"文件(&F)", "File(&F)", "फाइल(&F)"},
    {"新建…", "New…", "नया…"},
    {"输入出生资料…", "Enter Birth Data…", "जन्म विवरण दर्ज करें…"},
    {"打开…", "Open…", "खोलें…"},
    {"保存", "Save", "सहेजें"},
    {"另存为…", "Save As…", "इस रूप में सहेजें…"},
    {"导入星盘…", "Import Chart…", "कुंडली आयात करें…"},
    {"导出为 JHD（Jagannatha Hora / Parashara's Light）…",
     "Export as JHD (Jagannatha Hora / Parashara's Light)…", "JHD में निर्यात करें…"},
    {"打印星盘…", "Print Chart…", "कुंडली प्रिंट करें…"},
    {"载入示例盘（1990-01-01 北京）", "Load Sample Chart (1990-01-01 Beijing)",
     "सैंपल कुंडली लोड करें"},
    {"退出", "Exit", "बाहर निकलें"},
    {"编辑出生资料…", "Edit Birth Data…", "जन्म विवरण संपादित करें…"},
    {"出生资料(&B)", "Birth Data(&B)", "जन्म विवरण(&B)"},
    {"岁差（Ayanamsa）", "Ayanamsa", "अयनांश"},
    {"行运参考日期…", "Transit Reference Date…", "गोचर संदर्भ तिथि…"},
    {"视图(&V)", "View(&V)", "दृश्य(&V)"},
    {"数据页", "Data Pages", "डेटा पृष्ठ"},
    {"行星", "Planet", "ग्रह"},
    {"星历", "Ephemeris", "पंचांग"},
    {"六强", "Shadbala", "षड्बल"},
    {"八强", "Ashtakavarga", "अष्टवर्ग"},
    {"大运", "Mahadasha", "महादशा"},
    {"运势", "Transit", "गोचर"},
    {"流年", "Annual Transit", "वार्षिक गोचर"},
    {"星历五支", "Panchanga", "पंचांग पाँच अंग"},
    {"当前星历", "Current Ephemeris", "वर्तमान पंचांग"},
    {"星历查询", "Ephemeris Query", "पंचांग खोज"},
    {"流运(&T)", "Transits(&T)", "गोचर(&T)"},
    {"YOGA(&Y)", "YOGA(&Y)", "योग(&Y)"},
    {"合盘(&S)", "Synastry(&S)", "संयोजन(&S)"},
    {"Jaimini(&J)", "Jaimini(&J)", "जैमिनी(&J)"},
    {"帮助(&H)", "Help(&H)", "सहायता(&H)"},
    {"推荐书籍", "Recommended Books", "अनुशंसित पुस्तकें"},
    {"推荐书籍…", "Recommended Books…", "अनुशंसित पुस्तकें…"},
    {"吠陀占星 · 推荐读物", "Vedic Astrology · Recommended Reading", "वैदिक ज्योतिष · पठनीय ग्रन्थ"},
    {"关闭", "Close", "बंद करें"},
    {"软件使用", "User Guide", "उपयोग निर्देश"},
    {"内：本命盘　外：流年盘（Gochara）", "Inner: Birth Chart · Outer: Gochara (Transits)", "अन्तः जन्मकुण्डली · बहिः गोचर"},
    {"关于", "About", "परिचय"},
    {"关于 instar 印星", "About instar", "instar परिचय"},
    {"工具栏", "Toolbar", "उपकरण पट्टी"},
    {"本命盘", "Birth Chart", "जन्मकुण्डली"},
    {"财富", "Wealth", "धन"},
    {"兄弟姐妹与勇气", "Siblings and courage", "भ्रातृ एवं साहस"},
    {"住宅与不动产", "Home and property", "गृह एवं संपत्ति"},
    {"子女", "Children", "संतान"},
    {"婚姻与星曜力量", "Marriage and planetary strength", "विवाह एवं ग्रहबल"},
    {"事业与地位", "Career and status", "कर्म एवं पद"},
    {"父母", "Parents", "माता-पिता"},
    {"车马与安乐", "Vehicles and comfort", "वाहन एवं सुख"},
    {"信仰与修行", "Faith and spiritual practice", "श्रद्धा एवं साधना"},
    {"教育与悟性", "Education and learning", "शिक्षा एवं बुद्धि"},
    {"体力与强弱", "Physical strength and vitality", "बल एवं सामर्थ्य"},
    {"灾厄与考验", "Adversity and trials", "संकट एवं परीक्षा"},
    {"总体吉凶", "General fortune", "सामान्य शुभाशुभ"},
    {"综合品性", "Overall character", "समग्र स्वभाव"},
    {"一切事项", "All matters", "सर्व विषय"},
    {"设置", "Settings", "सेटिंग्स"},
    {"语言", "Language", "भाषा"},
    {"英文", "English", "अंग्रेज़ी"},
    {"中文", "Chinese", "चीनी"},
    {"梵文", "Sanskrit", "संस्कृत"},
    {"南方排盘", "South Indian Chart", "दक्षिणी कुंडली"},
    {"北方排盘", "North Indian Chart", "उत्तरी कुंडली"},
    {"分区", "Divisional Charts", "वर्ग कुंडलियाँ"},
    {"恢复本命上升", "Restore Natal Ascendant", "जन्म लग्न पुनः स्थापित करें"},
    {"以此行星为上升排盘 · %1", "Set as Ascendant · %1", "इस ग्रह को लग्न बनाएँ · %1"},
    {"分盘（Varga）", "Divisional Charts (Varga)", "वर्ग कुंडलियाँ"},
    {"当前星盘 YOGA", "Yogas in Current Chart", "वर्तमान कुंडली के योग"},
    {"主要 Jaimini 参数", "Key Jaimini Indicators", "मुख्य जैमिनी संकेत"},
    {"Charakaraka（自性 karaka）", "Charakaraka", "चरकारक"},
    {"Jaimini 相位", "Jaimini Aspects", "जैमिनी दृष्टि"},
    {"Jaimini 瑜伽", "Jaimini Yogas", "जैमिनी योग"},
    {"载入第二张盘…", "Load Second Chart…", "दूसरी कुंडली लोड करें…"},
    {"新建第二张盘…", "Enter Second Chart…", "दूसरी कुंडली दर्ज करें…"},
    {"未载入第二张盘", "No second chart loaded", "दूसरी कुंडली लोड नहीं हुई"},
    {"年份", "Year", "वर्ष"},
    {"起始年份", "Start Year", "आरंभ वर्ष"},
    {"生成流年表", "Generate Annual Table", "वार्षिक सारणी बनाएँ"},
    {"流年概览（未来十年）", "Annual Overview (Next 10 Years)", "वार्षिक अवलोकन"},
    {"星座", "Sign", "राशि"},
    {"度数", "Longitude", "अंश"},
    {"星宿", "Nakshatra", "नक्षत्र"},
    {"Pada", "Pada", "पद"},
    {"逆行", "Retrograde", "वक्री"},
    {"状态", "State", "अवस्था"},
    {"本命宫", "Natal House", "जन्म भाव"},
    {"行运分", "Transit Score", "गोचर अंक"},
    {"行运（Gochara）· 当前时刻", "Gochara (Transits) · Current Moment", "गोचर · वर्तमान क्षण"},
    {"速度", "Speed", "गति"},
    {"位置力", "Sthana", "स्थान"},
    {"方位力", "Dig", "दिक्"},
    {"时间力", "Kala", "काल"},
    {"运动力", "Cheshta", "चेष्टा"},
    {"自然力", "Naisargika", "नैसर्गिक"},
    {"相位力", "Drik", "दृक्"},
    {"总分", "Total", "कुल"},
    {"要求", "Required", "आवश्यक"},
    {"比率", "Ratio", "अनुपात"},
    {"参考点", "Reference", "संदर्भ"},
    {"参考日期", "Reference Date", "संदर्भ तिथि"},
    {"重新计算", "Refresh", "पुनः गणना"},
    {"主星", "Lord", "स्वामी"},
    {"起", "From", "से"},
    {"止", "To", "तक"},
    {"宫位", "House", "भाव"},
    {"自身BAV", "Own BAV", "स्व BAV"},
    {"宫SAV", "House SAV", "भाव SAV"},
    {"评分", "Score", "अंक"},
    {"强弱", "Strength", "बल"},
    {"月宫", "Moon House", "चंद्र भाव"},
    {"升宫", "Lagna House", "लग्न भाव"},
    {"吉宫", "Gochara", "गोचर"},
    {"判定", "Verdict", "निर्णय"},
    {"明细：大运 → 中运 → 小运", "Details: Mahadasha → Antardasha → Pratyantardasha",
     "विवरण: महादशा → अंतर्दशा → प्रत्यंतर"},
    {"周期", "Period", "अवधि"},
    {"年数", "Years", "वर्ष"},
    {"支", "Limb", "अंग"},
    {"值", "Value", "मान"},
    {"主星", "Lord", "स्वामी"},
    {"已过", "Elapsed", "व्यतीत"},
    {"说明", "Note", "टिप्पणी"},
    {"行星逐日黄经（恒星制，度分秒）", "Daily Planet Longitudes (Sidereal, DMS)",
     "ग्रहों की दैनिक लंबाई"},
    {"起始日期", "Start Date", "आरंभ तिथि"},
    {"出生日", "Birth Date", "जन्म तिथि"},
    {"今天", "Today", "आज"},
    {"连续天数", "Days", "दिन"},
    {"日期", "Date", "तिथि"},
    {"吉星 → 绿色", "Benefic → Green", "शुभ → हरा"},
    {"凶星 → 红色", "Malefic → Red", "अशुभ → लाल"},
    {"中性 → 黄色", "Neutral → Yellow", "मिश्रित → पीला"},
    {"庙旺 → 绿色闪烁", "Exalted → Green pulse", "उच्च → हरा"},
    {"入弱 → 红色闪烁", "Debilitated → Red pulse", "नीच → लाल"},
    {"中性 → 黄色闪烁", "Neutral → Yellow pulse", "मिश्रित → पीला"},
    {"计算失败", "Calculation Failed", "गणना विफल"},
    {"分盘计算失败", "Varga Calculation Failed", "वर्ग गणना विफल"},
    {"运势计算失败", "Transit Calculation Failed", "गोचर गणना विफल"},
    {"项目", "Item", "आइटम"},
    {"合计", "Total", "कुल"},
    {"BAV 合计", "BAV Total", "BAV कुल"},
    {"SAV 七表", "SAV (7 Tables)", "SAV (सात सारणियाँ)"},
    {"吉凶", "Fortune", "शुभाशुभ"},
    {"强", "Strong", "शक्तिशाली"},
    {"中", "Med.", "मध्यम"},
    {"弱", "Weak", "दुर्बल"},
    {"参考表", "Reference", "संदर्भ"},
    {"计入 SAV", "Counts in SAV", "SAV में शामिल"},
    {"是", "Yes", "हाँ"},
    {"否", "No", "नहीं"},
    {"白羊", "Aries", "मेष"},
    {"金牛", "Taurus", "वृषभ"},
    {"双子", "Gemini", "मिथुन"},
    {"巨蟹", "Cancer", "कर्क"},
    {"狮子", "Leo", "सिंह"},
    {"处女", "Virgo", "कन्या"},
    {"天秤", "Libra", "तुला"},
    {"天蝎", "Scorpio", "वृश्चिक"},
    {"射手", "Sagittarius", "धनु"},
    {"摩羯", "Capricorn", "मकर"},
    {"水瓶", "Aquarius", "कुम्भ"},
    {"双鱼", "Pisces", "मीन"},
    {"太阳", "Sun", "सूर्य"},
    {"月亮", "Moon", "चंद्र"},
    {"水星", "Mercury", "बुध"},
    {"金星", "Venus", "शुक्र"},
    {"火星", "Mars", "मंगल"},
    {"木星", "Jupiter", "बृहस्पति"},
    {"土星", "Saturn", "शनि"},
    {"罗睺", "Rahu", "राहु"},
    {"计都", "Ketu", "केतु"},
    {"上升", "Ascendant", "लग्न"},
    {"中运", "Antardasha", "अंतर्दशा"},
    {"小运", "Pratyantardasha", "प्रत्यंतर्दशा"},
    {"格子里的数字是星座编号（1 = 白羊）。点行星看它相位笼罩的宫位（吉绿 / 凶红 / 中性黄）；点星座编号看该宫宫主星强弱（庙旺绿 / 入弱红 / 中性黄，缓慢闪烁）",
     "Numbers are sign numbers (1 = Aries). Click a planet to see its aspects; click a sign number to see its lord's dignity.",
     "अंक राशि क्रमांक हैं (1 = मेष)। ग्रह पर क्लिक करें..."},
    {"软件使用", "User Guide", "उपयोग निर्देश"},
    // 0.6 新增文案
    {"查看全部 YOGA", "All Yogas", "सभी योग"},
    {"查看合盘结果", "View Synastry", "संयोजन देखें"},
    {"主要 Jaimini 参数", "Key Jaimini Indicators", "मुख्य जैमिनी संकेत"},
    {"Charakaraka（自性 karaka）", "Charakaraka", "चरकारक"},
    {"Jaimini 相位", "Jaimini Aspects", "जैमिनी दृष्टि"},
    {"Jaimini 瑜伽", "Jaimini Yogas", "जैमिनी योग"},
    {"按恒星黄经由高到低排列", "Sorted by sidereal longitude (descending)",
     "सिडेरियल लंबाई के अनुसार"},
    {"动宫 4/7/10，定宫 5/8/11，双宫 3/6/9",
     "Movable signs: 4/7/10; fixed: 5/8/11; dual: 3/6/9", "चर 4/7/10, स्थिर 5/8/11, द्विस्वभाव 3/6/9"},
    {"同宫", "Same Sign", "एक राशि"},
    {"角宫", "Kendra", "केंद्र"},
    {"三合宫", "Trikona", "त्रिकोण"},
    {"财宫", "Wealth House", "धन भाव"},
    {"困难宫", "Difficult House", "कष्ट भाव"},
    {"其他宫", "Other House", "अन्य भाव"},
    {"月亮关系：第一盘月亮在第 %1 宫见第二盘月亮（%2）；第二盘上升落第一盘第 %3 宫（%4）。",
     "Moon: partner's Moon is in house %1 from the first Moon (%2); partner's Ascendant falls in "
     "house %3 (%4).",
     "चंद्र संबंध: दूसरी कुंडली का चंद्र %1 भाव में (%2); दूसरा लग्न %3 भाव में (%4)।"},
    {"今日九曜恒星黄经（度分秒）", "Today's Nine Planet Longitudes (DMS)",
     "आज के नौ ग्रहों की लंबाई"},
    {"第 %1 宫 · %2 座", "House %1 · %2", "भाव %1 · %2 राशि"},
    {"第 %1 宫", "House %1", "भाव %1"},
    {"Lagna · %1", "Lagna · %1", "लग्न · %1"},
    {"打开失败", "Open Failed", "खोलना विफल"},
    {"未载入第二张盘", "No second chart loaded", "दूसरी कुंडली लोड नहीं हुई"},
    {"软件使用", "User Guide", "उपयोग निर्देश"},
    {"1. 文件 → 新建，输入出生日期、时间与地点；也可打开 .jys / .jhd 星盘。\n"
     "2. 星盘点行星看相位，点星座数字看宫主星强弱；悬浮数字显示该宫星座。\n"
     "3. 在盘面空白处右键：南方排盘 / 北方排盘 / 分区 / YOGA / 设置。\n"
     "4. 星历、流运、YOGA、合盘、Jaimini 菜单可查看相应分析页。\n"
     "5. 文件 → 设置 → 语言可切换英文、中文、梵文。",
     "1. File > New to enter birth data, or open a .jys / .jhd chart.\n"
     "2. Click a planet for aspects, a sign number for its lord's dignity; hover a number for "
     "the sign name.\n"
     "3. Right-click blank chart area for South / North Indian chart, divisions, YOGA, Settings.\n"
     "4. Use Ephemeris, Transits, YOGA, Synastry and Jaimini menus for analysis pages.\n"
     "5. File > Settings > Language switches English / Chinese / Sanskrit.",
     "1. फाइल > नया से जन्म विवरण दर्ज करें...\n2. ग्रह/राशि अंक पर क्लिक करें...\n"
     "3. खाली स्थान पर राइट-क्लिक करें...\n4. पंचांग, गोचर, योग, संयोजन, जैमिनी मेन्यू...\n"
     "5. भाषा बदलने के लिए फाइल > सेटिंग्स > भाषा।"},
    {"关于 instar 印星", "About instar", "instar परिचय"},
    {"一学因学习印占使用Workbuddy制作于2026年12月12日，版本：0.7",
     "Made by Yixue with WorkBuddy for studying Vedic astrology on 2026-12-12, version 0.7",
     "यिक्स्यू द्वारा WorkBuddy के साथ वैदिक ज्योतिष सीखने हेतु 2026-12-12 को बनाया गया, संस्करण 0.7"},
    {"小时", "Hour", "घंटा"},
    {"分钟", "Minute", "मिनट"},
    {"星历：Swiss Ephemeris（%1）", "Ephemeris: Swiss Ephemeris (%1)", "पंचांग: Swiss Ephemeris (%1)"},
    {"Moshier 内置", "Moshier built-in", "Moshier अंतर्निहित"},
    {"岁差：%1", "Ayanamsa: %1", "अयनांश: %1"},
    {"地名库：%1 个城市", "Place database: %1 cities", "स्थान डेटाबेस: %1 शहर"},
    {"大象瑜伽", "Gaja Kesari Yoga", "गजकेसरी योग"},
    {"水日瑜伽", "Budha-Aditya Yoga", "बुधादित्य योग"},
    {"罗叉瑜伽", "Ruchaka Yoga", "रुचक योग"},
    {"帕德拉瑜伽", "Bhadra Yoga", "भद्र योग"},
    {"天鹅瑜伽", "Hamsa Yoga", "हंस योग"},
    {"玛拉维亚瑜伽", "Malavya Yoga", "मालव्य योग"},
    {"沙沙瑜伽", "Shasha Yoga", "शश योग"},
    {"王瑜伽", "Raja Yoga", "राज योग"},
    {"财富瑜伽", "Dhana Yoga", "धन योग"},
    {"落陷解除瑜伽", "Neecha Bhanga Yoga", "नीचभंग योग"},
    {"苦行瑜伽", "Sannyasi Yoga", "संन्यासी योग"},
    {"王臣瑜伽（Raja Yoga）", "Raja Yoga", "राज योग"},
    {"自性居角（Atmakaraka in Kendra）", "Atmakaraka in Kendra", "आत्माकारक केंद्र में"},
    {"事业瑜伽（Karma Yoga）", "Karmakarta Yoga", "कर्मकारक योग"},
    {"入庙", "Own Sign", "स्व राशि"},
    {"擢升", "Exalted", "उच्च"},
    {"落陷", "Debilitated", "नीच"},
    {"中性", "Neutral", "मिश्रित"},
    {"（未指定地名）", "(no place specified)", "स्थान अज्ञात"},
    {"<b>%1</b>　%2　%3 %4　岁差 %5", "<b>%1</b>  %2  %3 %4  Ayanamsa %5",
     "<b>%1</b>  %2  %3 %4  अयनांश %5"},
    {"D%1 %2　分盘上升：%3　主题：%4", "D%1 %2  Division Ascendant: %3  Topic: %4",
     "D%1 %2  विभाग लग्न: %3  विषय: %4"},
    {"%1（%2）相位第 %3 宫 · %4 · 再点一次或点空白处取消",
     "%1 (%2) aspects houses %3 · %4 · click again or click blank to clear",
     "%1 (%2) %3 भावों को देखता है · %4"},
    {"第 %1 宫（%2）· 该宫无主星 · 再点一次或点空白处取消",
     "House %1 (%2) · no lord · click again or click blank to clear",
     "भाव %1 (%2) · कोई स्वामी नहीं"},
    {"第 %1 宫（%2）宫主星 %3 · 落 %4 · %5 · 再点一次或点空白处取消",
     "House %1 (%2) lord %3 in %4 · %5 · click again or click blank to clear",
     "भाव %1 (%2) का स्वामी %3 · %4 में · %5"},
    // 流年页：左侧跨度竖条 + 五级大运 + 行运表
    {"大运（五级）", "Mahadasha (5 Levels)", "महादशा (५ स्तर)"},
    {"流年（Gochara）", "Gochara (Transits)", "गोचर"},
    {"层级", "Level", "स्तर"},
    {"微运", "Sookshma", "सूक्ष्म"},
    {"瞬运", "Prana", "प्राण"},
    {"参考时刻", "Reference Moment", "संदर्भ क्षण"},
    {"十年", "10 Years", "१० वर्ष"},
    {"年", "Year", "वर्ष"},
    {"月", "Month", "मास"},
    {"日", "Day", "दिन"},
    {"上一格", "Prev", "पूर्व"},
    {"下一格", "Next", "अगला"},
    {"点一下按该跨度推进参考时刻", "Click to advance the reference date by this span",
     "क्लिक करें: संदर्भ तिथि इस अवधि से आगे बढ़े"},
    {"按所选跨度后退一格", "Step back by the selected span", "चयनित अवधि से पीछे"},
    {"按所选跨度前进一格", "Step forward by the selected span", "चयनित अवधि से आगे"},
    {"回到今天", "Back to today", "आज पर लौटें"},
    {"当前", "Now", "अभी"},
    {"自动 %1s", "Auto %1s", "स्वतः %1s"},
    {"按所选跨度前进一格；连点三下自动运行",
     "Step forward by the selected span; click three times to auto-run",
     "चयनित अवधि से आगे; तीन बार क्लिक करें: स्वतः चले"},
    {"自动运行中，点一下暂停", "Auto-running: click to pause", "स्वतः चल रहा है: रोकने के लिए क्लिक"},
    {"按当前跨度每 %1 秒自动前进（点 ▶ 暂停）",
     "Auto-advance every %1s by the selected span (click ▶ to pause)",
     "हर ५ सेकंड स्वतः आगे (रोकने हेतु ▶)"},
    {"勾选后实时跟随此刻，时间与行运每秒刷新",
     "Check to follow this moment live; time and transits refresh every second",
     "चालू रखें: समय व गोचर प्रति सेकंड अद्यतन"},
    {"设为此刻（含时分秒）", "Set to this moment (h:m:s)", "इस क्षण पर सेट करें"},
    // 0.62 补全：此前英文模式遗漏的文案
    {"对软件有什么建议可通过Email联系：546031617@qq.com",
     "Suggestions or feedback? Email: 546031617@qq.com",
     "सुझाव या प्रतिक्रिया: ईमेल 546031617@qq.com"},
    {"大运主星落宫点数（自当前大运起 9 个）", "Mahadasha lord house points (9 from current dasha)", "महादशा स्वामी भाव अंक"},
    {"行运吉凶（吉宫自本命月亮起算；Vedha 妨碍与 Kakshya 细分）",
     "Transit results (benefic houses from natal Moon; Vedha & Kakshya)", "गोचर परिणाम"},
    {"可用键盘直接输入年份（1200–2999），也可用上下箭头逐步调整",
     "Type the year directly (1200-2999) or use the arrow keys", "वर्ष टाइप करें (1200-2999)"},
    {"把起始日期设回出生日", "Reset start date to birth date", "जन्म तिथि पर रीसेट"},
    {" 年", " Year", " वर्ष"},
    {" 月", " Month", " मास"},
    {" 日", " Day", " दिन"},
    {"瑜伽", "Yoga", "योग"},
    {"梵文名", "Sanskrit", "संस्कृत"},
    {"构成", "Composition", "संघटन"},
    {"合盘", "Synastry", "संयोजन"},
    // Jaimini 页：Charakaraka 角色名与三条瑜伽名（说明由 core 生成英文版）
    {"自性 Karaka（Atmakaraka）", "Atmakaraka (self)", "आत्मकारक"},
    {"事业 Karaka（Amatyaraka）", "Amatyaraka (career)", "अमात्यकारक"},
    {"子女 Karaka（Putrakaraka）", "Putrakaraka (children)", "पुत्रकारक"},
    {"修行 Karaka（Naishtikaraka）", "Naishthikaraka (renunciation)", "नैष्ठिककारक"},
    {"婚姻 Karaka（Darakaraka）", "Darakaraka (spouse)", "दारकारक"},
    {"父亲 Karaka（Pitrukaraka）", "Pitrukaraka (father)", "पितृकारक"},
    {"母亲 Karaka（Matrukaraka）", "Matrukaraka (mother)", "मातृकारक"},
    {"排放 Karaka（Spotikaraka）", "Spotikaraka (miscellaneous)", "स्पोटिकारक"},
    {"王臣瑜伽（Raja Yoga）", "Raja Yoga (king and minister)", "राजयोग"},
    {"自性居角（Atmakaraka in Kendra）", "Atmakaraka in Kendra", "आत्मकारक केन्द्र में"},
    {"事业瑜伽（Karma Yoga）", "Karma Yoga (career)", "कर्मयोग"},
    {"类别", "Category", "श्रेणी"},
    {"名称", "Name", "नाम"},
    {"内容", "Content", "सामग्री"},
    {"第一盘", "Chart 1", "कुंडली 1"},
    {"第二盘", "Chart 2", "कुंडली 2"},
    {"宫位关系", "House relation", "भाव संबंध"},
    {"尚未计算大运", "Dasha not calculated", "दशा नहीं निकाली गई"},
    {"点击大运可切换下方中运 · 红框 = 参考日期所处周期　%1 → %2",
     "Click a mahadasha to switch antardasha · Red = reference period　%1 → %2",
     "महादशा चुनें · लाल = संदर्भ अवधि　%1 → %2"},
    {"　查看：%1", "　View: %1", "　देखें: %1"},
    {"参考 %1", "Reference %1", "संदर्भ %1"},
    {"自身中运：%1 → %2", "Own antardasha: %1 → %2", "स्व अंतर्दशा: %1 → %2"},
    {" · 中运 %2", " · Antardasha %2", " · अंतर्दशा %2"},
    {"（%4 年）", "(%4 years)", "(%4 वर्ष)"},
    {"（%5 年）", "(%5 years)", "(%5 वर्ष)"},
    {"出生资料", "Birth Data", "जन्म विवरण"},
    {"出生日期", "Birth Date", "जन्म तिथि"},
    {"出生时间", "Birth Time", "जन्म समय"},
    {"出生地（直接输入地名，列表里点选即带出经纬度与时区）",
     "Birth place (type a name; select a row to fill coordinates and time zone)", "जन्म स्थान"},
    {"任意输入，如：北京 / 拉哈镇 / 讷河 / Shanghai / New York（也可只填坐标）",
     "Type any place, e.g. Beijing / Shanghai / New York (or coordinates only)", "कोई भी स्थान"},
    {"地名库未加载：可直接输入地名，再手工填写下面的经纬度。",
     "Place database not loaded: type a place and fill in the coordinates below.", "स्थान डेटाबेस लोड नहीं"},
    {"边输入边检索（中文 / 拼音 / 英文，含乡镇级，共 %1 条）；选中条目后经纬度与时区自动填好，也可以只手工填坐标。",
     "Search as you type (Chinese / Pinyin / English, %1 places); selecting an entry fills coordinates and time zone.", "खोजते समय परिणाम"},
    {"经纬度（度分秒）", "Coordinates (DMS)", "निर्देशांक"},
    {"纬度", "Latitude", "अक्षांश"},
    {"经度", "Longitude", "देशांतर"},
    {"时区", "Time Zone", "समय क्षेत्र"},
    {"手动指定", "Set manually", "मैन्युअल"},
    {" 小时", " hours", " घंटे"},
    {"恒星黄道基准", "Sidereal zodiac reference", "सिडेरियल राशि"},
    {"确定", "OK", "ठीक"},
    {"取消", "Cancel", "रद्द"},
    {"N 北纬", "N Latitude", "N"},
    {"S 南纬", "S Latitude", "S"},
    {"E 东经", "E Longitude", "E"},
    {"W 西经", "W Longitude", "W"},
    {"输入地名后这里显示候选，例如：北京 / 拉哈镇 / Nanning / Paris",
     "Candidates appear here as you type, e.g. Beijing / Nanning / Paris", "उम्मीदवार यहाँ"},
    {"未找到「%1」，可直接用这个名字并手工填经纬度",
     "No match for “%1”; you can keep the name and enter coordinates manually", "%1 नहीं मिला"},
    {"找到 %1 条，点一下（或按回车）即回填经纬度与时区。",
     "%1 matches found; click one (or press Enter) to fill coordinates and time zone.", "%1 परिणाम मिले"},
    {"已选用 %1　时区 %2", "Selected %1　Time zone %2", "चयनित %1　क्षेत्र %2"},
    {"　人口约 %1", "　Pop. ~%1", "　जनसंख्या ~%1"},
    {"　（仅有罗马字，可用拼音检索）", "　(Romanized only; searchable by pinyin)", "　(रोमन लिपि)"},
    {"已手工修改经纬度，地名对应的时区不再套用；如需精确时区，请重新从列表选城市或勾选「手动指定」。",
     "Coordinates changed manually; the place time zone no longer applies. Select a city again or check “Set manually”.", "निर्देशांक बदले"},
    {"未选地名，按经度估算，可在下方手动指定",
     "No place selected; estimated from longitude. Set manually below.", "स्थान नहीं चुना"},
    {"　（当地夏令时）", "　(local daylight saving)", "　(स्थानीय DST)"},
    {"坐标超出范围", "Coordinates out of range", "निर्देशांक सीमा से बाहर"},
    {"纬度需在 ±90°、经度需在 ±180° 之内。", "Latitude must be within ±90°, longitude within ±180°.", "अक्षांश ±90°, देशांतर ±180°"},
    {"时区超出范围", "Time zone out of range", "समय क्षेत्र सीमा से बाहर"},
    {"时区偏移需在 -12 至 +14 小时之间。", "Time zone offset must be between -12 and +14 hours.", "ऑफसेट -12 से +14"},
    {"未找到「%1」。这个名字会原样保留，请手动填写下面的经纬度与时区。",
     "No match for “%1”. The name will be kept; please fill in coordinates and time zone below.", "%1 नहीं मिला"},
    {"尚未计算", "Not calculated", "नहीं निकाला गया"},
    {"主工具栏", "Main Toolbar", "मुख्य टूलबार"},
    {"无表", "No table", "कोई सारणी नहीं"},
    {"   [参考日所处]", "   [at reference date]", "   [संदर्भ तिथि पर]"},
    {"导入失败", "Import Failed", "आयात विफल"},
    {"保存失败", "Save Failed", "सहेजना विफल"},
    {"导出失败", "Export Failed", "निर्यात विफल"},
    {"打印失败", "Print Failed", "प्रिंट विफल"},
    {"打开星盘", "Open Chart", "कुंडली खोलें"},
    {"保存星盘", "Save Chart", "कुंडली सहेजें"},
    {"打印星盘", "Print Chart", "कुंडली प्रिंट करें"},
    {"已保存到 ", "Saved to ", "सहेजा गया: "},
    {"已导出 JHD：", "Exported JHD: ", "JHD निर्यात: "},
    {"已载入「%1」：%2-%3-%4 %5:%6", "Loaded “%1”: %2-%3-%4 %5:%6", "%1 लोड: %2-%3-%4 %5:%6"},
    {"（JHD 不保存岁差，读取方以自己的设置计算）",
     "(JHD does not store ayanamsa; the reader computes it with its own setting)",
     "(JHD में अयनांश नहीं)"},
    {"还没有可打印的星盘，请先输入出生资料。",
     "No chart to print yet. Please enter birth data first.", "प्रिंट हेतु कोई कुंडली नहीं"},
    {"无法初始化打印机。", "Unable to initialize the printer.", "प्रिंटर शुरू नहीं हो सका"},
    {"行星位置", "Planet Positions", "ग्रह स्थिति"},
    {"大运", "Mahadasha", "महादशा"},
    {"中运", "Antardasha", "अंतर्दशा"},
    {"小运", "Pratyantardasha", "प्रत्यंतर्दशा"},
    {"参考点：%1　BAV 合计 %2 分（固定值，%3）　列 = 从上升起算的宫位，「宫:星座」= %4\n"
     "● = 该贡献者在此宫投下 1 个吉点；BAV 单格 0–8。"
     "SAV 为七张行星 BAV 之和（Lagna 表不计入），恒 337，基准线 28。"
     "D1 星盘右上角的淡色小数字即该宫 SAV 分数。",
     "Reference: %1　BAV total %2 (fixed, %3)　Columns = houses from the Ascendant, “house:sign” = %4\n"
     "● = this contributor casts 1 benefic point in the house; BAV cell 0–8.\n"
     "SAV is the sum of seven planetary BAVs (Lagna excluded), always 337, baseline 28.\n"
     "The faint number at the upper-right of a D1 cell is that house's SAV.",
     "संदर्भ बिंदु: %1　BAV कुल %2"},
    {"<b>参考 %1</b>　大运 <b>%2</b> %3<br>中运 <b>%4</b> %5<br>"
     "综合 <b>%6 / %7</b>　行运均分 %8　"
     "<span style='color:#666'>综合 = 0.40×大运 + 0.20×中运 + 0.40×行运</span>",
     "<b>Ref %1</b>　Mahadasha <b>%2</b> %3<br>Antardasha <b>%4</b> %5<br>"
     "Overall <b>%6 / %7</b>　Transit avg %8　"
     "<span style='color:#666'>Overall = 0.40×Mahadasha + 0.20×Antardasha + 0.40×Transit</span>",
     "<b>संदर्भ %1</b>"},
    {"出生地本地曜日（第 %1 日）", "Local weekday at birth (day %1)", "जन्म स्थानीय वार %1"},
    {"朔望月共 60 个半日支，每 6° 一支", "Synodic month has 60 karana halves, one per 6°", "60 करण, हर 6° एक"},
    {"<b>星历五支</b>　太阳 %1　月亮 %2　月亮超前 %3　·　岁差 %4 %5　·　时区 UTC%6%7",
     "<b>Five Panchanga limbs</b>　Sun %1　Moon %2　Moon ahead %3　·　Ayanamsa %4 %5　·　TZ UTC%6%7",
     "<b>पंचांग पाँच अंग</b>"},
    {"月亮超前太阳 ", "Moon ahead of Sun ", "चंद्र सूर्य से आगे "},
    {"月亮恒星黄经 ", "Moon sidereal longitude ", "चंद्र सिडेरियल लंबाई "},
    {"日月黄经之和 ", "Sum of Sun and Moon longitudes ", "सूर्य+चंद्र लंबाई योग "},
    // ── 0.63：页内动态生成的表格与说明。这些文本由各 update*() 现算，
    //    不经过 I18n::apply 的控件遍历，必须在这里登记，生成时套 I18n::tr。
    {"%1宫", "H%1", "भाव %1"},
    {"Tithi 月日", "Tithi", "तिथि"},
    {"Vara 曜日", "Vara", "वार"},
    {"Nakshatra 月宿", "Nakshatra", "नक्षत्र"},
    {"Yoga 瑜伽", "Yoga", "योग"},
    {"Karana 半日支", "Karana", "करण"},
    {"%1 %2（第 %3 支）", "%1 %2 (limb %3)", "%1 %2 (अंग %3)"},
    {"%1（第 %2）", "%1 (No. %2)", "%1 (क्रम %2)"},
    {"%1（%2）", "%1 (%2)", "%1 (%2)"},
    {"（逆行）", " (retrograde)", " (वक्री)"},
    {"%1·第%2宫", "%1 · house %2", "%1 · भाव %2"},
    {"自本命月亮第 %1 宫有%2 行运，按 Vedha 妨碍本宫吉运",
     "%2 transits house %1 from the natal Moon; Vedha obstructs this house's fortune",
     "जन्म चंद्र से %1 भाव में %2 का गोचर; वेध बाधा"},
    {"吉", "Good", "शुभ"},
    {"平", "Fair", "सम"},
    {"凶", "Bad", "अशुभ"},
    {"无", "None", "शून्य"},
    {"28 线", "28 line", "28 रेखा"},
    {"（%1 起）", " (from %1)", " (%1 से)"},
    {"月亮 <b>第%1宿 %2</b>（%3）第 <b>%4</b> pada　出生大运 <b>%5</b>：已过 %6 年，余额 %7 年，"
     "真实起点 %8<br>参考 %9 所处：%10",
     "Moon <b>nakshatra %1 %2</b>%3, pada <b>%4</b>　Birth Mahadasha <b>%5</b>: %6 yr elapsed, "
     "%7 yr remaining, true start %8<br>Reference %9 → %10",
     "चंद्र <b>नक्षत्र %1 %2</b>%3, पद <b>%4</b>　जन्म महादशा <b>%5</b>: %6 वर्ष व्यतीत, "
     "%7 शेष, वास्तविक आरंभ %8<br>संदर्भ %9 → %10"},
    // 岁差中文名（出生资料下拉框与「出生资料 → 岁差」菜单以中文名作键）
    {"拉希里（Chitrapaksha）", "Lahiri (Chitrapaksha)", "लहिरी (चित्रपक्ष)"},
    {"拉曼（Raman）", "B.V. Raman", "रमन"},
    {"克里希那穆提（KP）", "Krishnamurti (KP)", "कृष्णमूर्ति"},
    {"费根-布拉德利", "Fagan-Bradley", "फेगन-ब्रैडली"},
    {"真 Chitra", "True Chitra", "सत्य चित्रा"},
    {"尤克泰斯瓦", "Sri Yukteswar", "युक्तेश्वर"},
    {"巴辛（J.N. Bhasin）", "J.N. Bhasin", "भासिन"},
    {"真 Pushya", "True Pushya", "सत्य पुष्य"},
};

QString lookup(const QString& source, Lang language) {
    for (const Entry& entry : kEntries) {
        if (source != QString::fromUtf8(entry.zh)) continue;
        const char* text = language == Lang::English ? entry.en
                           : language == Lang::Sanskrit ? entry.sa : entry.zh;
        return QString::fromUtf8(text);
    }
    return source;
}

// 在对象上缓存「原文 / 上次译文」，这样动态重写的表头再次翻译时不会把译文当原文。
QString localized(QObject* object, const char* key, const QString& current, Lang language) {
    const QString srcKey = QString("i18n_src_") + QString::fromLatin1(key);
    const QString dstKey = QString("i18n_dst_") + QString::fromLatin1(key);
    QString source = current;
    if (object->property(srcKey.toUtf8().constData()).isValid() &&
        current == object->property(dstKey.toUtf8().constData()).toString()) {
        source = object->property(srcKey.toUtf8().constData()).toString();
    }
    object->setProperty(srcKey.toUtf8().constData(), source);
    const QString result = lookup(source, language);
    object->setProperty(dstKey.toUtf8().constData(), result);
    return result;
}

// QTableWidgetItem / QTreeWidgetItem 不是 QObject，用 UserRole 缓存原文与译文。
QString localizedItem(QTableWidgetItem* item, Lang language) {
    const QString current = item->text();
    const QString sourceData = item->data(Qt::UserRole).toString();
    const QString source = (!sourceData.isEmpty() &&
                            current == item->data(Qt::UserRole + 1).toString())
                               ? sourceData : current;
    item->setData(Qt::UserRole, source);
    const QString result = lookup(source, language);
    item->setData(Qt::UserRole + 1, result);
    return result;
}

QString localizedTreeItem(QTreeWidgetItem* item, int column, Lang language) {
    const QString current = item->text(column);
    const QString sourceData = item->data(column, Qt::UserRole).toString();
    const QString source = (!sourceData.isEmpty() &&
                            current == item->data(column, Qt::UserRole + 1).toString())
                               ? sourceData : current;
    item->setData(column, Qt::UserRole, source);
    const QString result = lookup(source, language);
    item->setData(column, Qt::UserRole + 1, result);
    return result;
}

void translateAction(QAction* action, Lang language) {
    if (!action) return;
    if (action->menu()) {
        for (QAction* child : action->menu()->actions()) translateAction(child, language);
    }
    if (!action->text().isEmpty()) {
        action->setText(localized(action, "text", action->text(), language));
    }
    if (!action->toolTip().isEmpty()) {
        action->setToolTip(localized(action, "tip", action->toolTip(), language));
    }
}

}  // namespace

// 静态局部变量放在函数里避免全局初始化顺序问题。
Lang& I18n::language_ref() {
    static Language current = Language::Chinese;
    return current;
}

Lang I18n::language() { return language_ref(); }

void I18n::setLanguage(Language language) { language_ref() = language; }

QString I18n::tr(const QString& source) { return translated(source, language()); }

QString I18n::translated(const QString& source, Language language) {
    return lookup(source, language);
}

QString I18n::languageName(Language language) {
    switch (language) {
        case Language::English: return QStringLiteral("English");
        case Language::Sanskrit: return QStringLiteral("संस्कृत");
        case Language::Chinese:
        default: return QStringLiteral("中文");
    }
}

void I18n::applyAction(QAction* action) { translateAction(action, language()); }

void I18n::applyMenu(QMenu* menu) {
    if (!menu) return;
    menu->setTitle(localized(menu, "title", menu->title(), language()));
    for (QAction* action : menu->actions()) translateAction(action, language());
}

void I18n::apply(QWidget* root) {
    if (!root) return;
    const Language language = I18n::language();

    root->setWindowTitle(localized(root, "windowTitle", root->windowTitle(), language));

    for (QMenuBar* bar : root->findChildren<QMenuBar*>()) {
        for (QAction* action : bar->actions()) translateAction(action, language);
    }
    for (QMenu* menu : root->findChildren<QMenu*>()) {
        menu->setTitle(localized(menu, "title", menu->title(), language));
        for (QAction* action : menu->actions()) translateAction(action, language);
    }
    // 工具栏 / 停靠窗口的标题只在浮动或自定义时露出，也一并过一遍。
    for (QToolBar* bar : root->findChildren<QToolBar*>()) {
        bar->setWindowTitle(localized(bar, "windowTitle", bar->windowTitle(), language));
    }
    for (QDockWidget* dock : root->findChildren<QDockWidget*>()) {
        dock->setWindowTitle(localized(dock, "windowTitle", dock->windowTitle(), language));
    }
    for (QLabel* label : root->findChildren<QLabel*>()) {
        const QString text = label->text();
        // 富文本里有标签，整体替换会破坏格式；这类文案在构造时就写好目标语言。
        if (!text.isEmpty() && !text.contains('<')) {
            label->setText(localized(label, "text", text, language));
        }
    }
    for (QAbstractButton* button : root->findChildren<QAbstractButton*>()) {
        if (!button->text().isEmpty()) {
            button->setText(localized(button, "text", button->text(), language));
        }
        if (!button->toolTip().isEmpty()) {
            button->setToolTip(localized(button, "tip", button->toolTip(), language));
        }
    }
    for (QTabWidget* tabs : root->findChildren<QTabWidget*>()) {
        const QSignalBlocker blocker(tabs);
        for (int i = 0; i < tabs->count(); ++i) {
            const QString key = QString("tab_%1").arg(i);
            tabs->setTabText(i, localized(tabs, key.toUtf8().constData(),
                                          tabs->tabText(i), language));
        }
    }
    for (QTableWidget* table : root->findChildren<QTableWidget*>()) {
        const QSignalBlocker blocker(table);
        for (int column = 0; column < table->columnCount(); ++column) {
            QTableWidgetItem* item = table->horizontalHeaderItem(column);
            if (!item) continue;
            item->setText(localizedItem(item, language));
        }
    }
    for (QTreeWidget* tree : root->findChildren<QTreeWidget*>()) {
        if (!tree->headerItem()) continue;
        const QSignalBlocker blocker(tree);
        for (int column = 0; column < tree->columnCount(); ++column) {
            tree->headerItem()->setText(column,
                                        localizedTreeItem(tree->headerItem(), column, language));
        }
    }
    for (QComboBox* combo : root->findChildren<QComboBox*>()) {
        const QSignalBlocker blocker(combo);
        for (int i = 0; i < combo->count(); ++i) {
            const QString key = QString("item_%1").arg(i);
            combo->setItemText(i, localized(combo, key.toUtf8().constData(),
                                            combo->itemText(i), language));
        }
    }
    for (QSpinBox* spin : root->findChildren<QSpinBox*>()) {
        if (!spin->suffix().isEmpty()) {
            spin->setSuffix(localized(spin, "suffix", spin->suffix(), language));
        }
    }
}


QString I18n::placeLabel(const QString& chineseLabel) {
    if (language() == Language::Chinese || chineseLabel.isEmpty()) return chineseLabel;
    // 解析 "城市 · 国家（行政区）"（全角中点 U+00B7 / 半角括号或全角括号）。
    const QString label = chineseLabel.trimmed();
    QString city = label;
    QString country;
    QString admin;
    int sep = label.indexOf(QChar(0x00B7));  // ·
    if (sep > 0) {
        city = label.left(sep).trimmed();
        QString rest = label.mid(sep + 1).trimmed();
        // 行政区：全角（）或半角()
        int open = rest.indexOf(QChar(0xFF08));  // （
        int close = rest.indexOf(QChar(0xFF09)); // ）
        if (open < 0) { open = rest.indexOf('('); close = rest.indexOf(')'); }
        if (open >= 0) {
            country = rest.left(open).trimmed();
            admin = (close > open) ? rest.mid(open + 1, close - open - 1).trimmed() : rest.mid(open + 1).trimmed();
        } else {
            country = rest;
        }
    }
    auto pinyin = [](const QString& text) -> QString {
        if (text.isEmpty()) return QString();
        const std::string py = jyotish::toPinyin(text.toStdString());
        if (py.empty()) return text;
        QString out = QString::fromStdString(py);
        out[0] = out[0].toUpper();
        return out;
    };
    QString result;
    if (!jyotish::hasChinese(city.toStdString())) result = city;
    else result = pinyin(city);
    if (!country.isEmpty()) {
        const char* en = jyotish::countryNameEnglish(country.toStdString());
        result += QString::fromUtf8(" · ") + (en ? QString::fromLatin1(en) : pinyin(country));
    }
    if (!admin.isEmpty()) {
        const char* adminEn = jyotish::countryNameEnglish(admin.toStdString());
        result += " (" + (adminEn ? QString::fromLatin1(adminEn) : pinyin(admin)) + ")";
    }
    return result;
}
