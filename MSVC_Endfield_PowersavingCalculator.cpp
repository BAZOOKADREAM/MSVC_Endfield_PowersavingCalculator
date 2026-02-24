// switch_config_no_main.cpp
// MSVC 编译示例（Developer Command Prompt）:
//   cl /EHsc /O2 switch_config_no_main.cpp /Fe:switch_config_no_main.exe

#include <iostream>
#include <string>
#include <vector>
#include <array>
#include <bitset>
#include <cmath>
#include <limits>
#include <iomanip>

// 典型电池容量与四档冗余（按顺序 低, 中, 高, 极高）
static constexpr std::array<int, 3> KNOWN_X = { 32000, 22000, 8400 };
static constexpr std::array<std::array<double, 4>, 3> REDUNDANCY_TABLE = { {
    {{0.005, 0.01, 0.02, 0.05}}, // for 32000
    {{0.01,  0.02, 0.03, 0.06}}, // for 22000
    {{0.02,  0.04, 0.06, 0.10}}  // for 8400
} };
static const std::array<const char*, 4> LEVEL_NAMES = {
    "低 (Low)", "中 (Medium)", "高 (High)", "极高 (Max)"
};

// 从 x 与等级索引取得冗余比例（若 x 非已知值，按阈值归类）
double get_redundancy_fraction(int x, int level_index) {
    for (size_t i = 0; i < KNOWN_X.size(); ++i) {
        if (x == KNOWN_X[i]) return REDUNDANCY_TABLE[i][level_index];
    }
    if (x >= 25000) return REDUNDANCY_TABLE[0][level_index];
    if (x >= 15000) return REDUNDANCY_TABLE[1][level_index];
    return REDUNDANCY_TABLE[2][level_index];
}

// 安全读整数（带提示、默认值可选）
int prompt_int(const std::string& prompt, int default_value = std::numeric_limits<int>::min()) {
    while (true) {
        if (default_value != std::numeric_limits<int>::min()) {
            std::cout << prompt << " [" << default_value << "]: ";
        }
        else {
            std::cout << prompt << ": ";
        }
        int v;
        if (std::cin >> v) {
            // consume trailing newline in stream for next input
            return v;
        }
        // 读取失败，清理并重试
        std::cin.clear();
        std::string dummy;
        std::getline(std::cin, dummy);
        std::cout << "输入无效，请输入整数。\n";
    }
}

// 安全读浮点数
double prompt_double(const std::string& prompt, double default_value = std::numeric_limits<double>::quiet_NaN()) {
    while (true) {
        if (!std::isnan(default_value)) {
            std::cout << prompt << " [" << default_value << "]: ";
        }
        else {
            std::cout << prompt << ": ";
        }
        double v;
        if (std::cin >> v) {
            return v;
        }
        std::cin.clear();
        std::string dummy;
        std::getline(std::cin, dummy);
        std::cout << "输入无效，请输入数字（可含小数点）。\n";
    }
}

// 主要计算函数：主链末端接回收（不并到输出）
struct Result {
    bool possible;
    int M;                 // 0..4095
    std::string f12;       // 12-bit string high->low
    double P_out;
    double redundancy_power; // P_out - t
    double recovered;        // x - P_out
    double t_adj;
    std::string note;
};

Result compute_config_no_main(double x, double t, double redundancy_fraction) {
    Result r;
    r.possible = false;
    if (x <= 0.0) {
        r.note = "输入 x 必须为正数。";
        return r;
    }
    if (t <= 0.0) {
        r.possible = true;
        r.M = 0;
        r.f12 = "000000000000";
        r.P_out = 0.0;
        r.redundancy_power = -t;
        r.recovered = x;
        r.t_adj = 0.0;
        r.note.clear();
        return r;
    }
    r.t_adj = t * (1.0 + redundancy_fraction);
    double need = 4096.0 * r.t_adj / x;
    // ceil 返回 double，转为 long long 再判断
    long long Mll = static_cast<long long>(std::ceil(need - 1e-12)); // 小偏移避免浮点边界问题
    if (Mll < 0) Mll = 0;
    if (Mll > 4095) {
        r.note = "不可达：带冗余后的目标超过最大可输出 (4095/4096 * x)。";
        r.possible = false;
        return r;
    }
    r.possible = true;
    r.M = static_cast<int>(Mll);
    std::bitset<12> b(r.M);
    r.f12 = b.to_string(); // 高位为第1个分流器
    r.P_out = x * (static_cast<double>(r.M) / 4096.0);
    r.redundancy_power = r.P_out - t;
    r.recovered = x - r.P_out;
    return r;
}

int main() {
    std::cout << "=== 12位分流器配置计算（主链末端接回收） ===\n";
    std::cout << "典型电池选项：\n1) 32000 (低容武陵电池)\n2) 22000 (高容谷地电池)\n3) 8400 (中容谷地电池)\n";
    std::cout << "按回车手动输入 x，或输入 1/2/3 选择典型值: ";

    // 读取首个 token（可能是空行），为了兼容性使用 std::string
    std::string first;
    if (!(std::cin >> first)) {
        return 0;
    }

    int x = 0;
    if (first == "1") {
        x = 32000;
    }
    else if (first == "2") {
        x = 22000;
    }
    else if (first == "3") {
        x = 8400;
    }
    else {
        // first 不是 1/2/3，把它当作用户输入的 x（尝试解析为整数）
        try {
            x = std::stoi(first);
        }
        catch (...) {
            // 如果解析失败，提示并使用 prompt_int
            std::cout << "选择无效或输入非整数，进入手动输入模式。\n";
            x = prompt_int("请输入电池容量 x（正整数）");
        }
    }

    double t = prompt_double("请输入目标输出功率 t（正数）");
    std::cout << "防断电等级（1-4）说明：\n";
    for (int i = 0; i < 4; ++i) {
        std::cout << "  " << (i + 1) << ". " << LEVEL_NAMES[i] << "\n";
    }
    int lvl = prompt_int("选择防断电等级 (1-4)", 1);
    if (lvl < 1 || lvl > 4) {
        std::cout << "等级无效，使用默认等级 1（低）。\n";
        lvl = 1;
    }
    int level_index = lvl - 1;

    double redundancy_frac = get_redundancy_fraction(x, level_index);

    std::cout << "\n已选: x = " << x << ", t = " << std::fixed << std::setprecision(6) << t
        << ", 等级 = " << LEVEL_NAMES[level_index]
        << " (冗余 " << (redundancy_frac * 100.0) << "%)\n";
    //std::cout << "注意：当前情形主链末端接回收（主链默认不并到输出）。\n";

    Result res = compute_config_no_main(static_cast<double>(x), t, redundancy_frac);

    if (!res.possible) {
        std::cout << "\n结果：不可达。原因： " << res.note << "\n";
        double max_out = x * (4095.0 / 4096.0);
        std::cout << "最大可输出 = " << std::fixed << std::setprecision(6) << max_out
            << " (即所有 12 个旁路并到输出，但主链未并入)。\n";
        return 0;
    }

    std::cout << "\n--- 计算结果 ---\n";
    std::cout << "12位 f (高位对应分流器1 -> 低位分流器12): " << res.f12 << "\n";
    std::cout << "M (0..4095) = " << res.M << "\n";
    std::cout << "P_out = " << std::fixed << std::setprecision(6) << res.P_out << "\n";
    std::cout << "相对于原始目标 t 的冗余功率 (P_out - t) = " << res.redundancy_power << "\n";
    std::cout << "回收功率 (x - P_out) = " << res.recovered << "\n";
    std::cout << "-----------------\n";
	system("pause"); // 在 Windows 上暂停，等待用户按键
    return 0;
}
