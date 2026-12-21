#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "challenge.hpp"

#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iomanip>
#include <random>
#include <sstream>

static std::mt19937& GetRng() {
    static std::mt19937 rng([]() {
        std::random_device rd;
        uint64_t seed = ((uint64_t)rd() << 32) ^ (uint64_t)GetTickCount64() ^ (uint64_t)GetCurrentProcessId();
        return (uint32_t)(seed ^ (seed >> 32));
    }());
    return rng;
}

static int RandRange(int lo, int hi) {
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(GetRng());
}

static uint8_t RotL8(uint8_t v, uint8_t r) {
    r &= 7;
    if (r == 0) return v;
    return (uint8_t)((v << r) | (v >> (8 - r)));
}

static uint8_t SwapNibbles(uint8_t v) {
    return (uint8_t)(((v & 0x0F) << 4) | ((v & 0xF0) >> 4));
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], n);
    return w;
}

std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}

const wchar_t* DifficultyName(Difficulty d) {
    switch (d) {
        case Difficulty::EASY:      return L"1. DỄ (Easy)";
        case Difficulty::MEDIUM:    return L"2. TRUNG BÌNH (Medium)";
        case Difficulty::HARD:      return L"3. KHÓ (Hard)";
        case Difficulty::VERY_HARD: return L"4. RẤT KHÓ (Very Hard)";
        case Difficulty::NIGHTMARE: return L"5. ÁC MỘNG (Nightmare)";
    }
    return L"";
}

const wchar_t* DifficultyShort(Difficulty d) {
    switch (d) {
        case Difficulty::EASY:      return L"DỄ";
        case Difficulty::MEDIUM:    return L"TRUNG BÌNH";
        case Difficulty::HARD:      return L"KHÓ";
        case Difficulty::VERY_HARD: return L"RẤT KHÓ";
        case Difficulty::NIGHTMARE: return L"ÁC MỘNG";
    }
    return L"";
}

static std::string GeneratePasswordForDifficulty(Difficulty d) {
    static const char* kEasyWords[] = { "cat", "dog", "sun", "pen", "box", "ice", "tea", "hat", "sky", "red" };
    static const char* kMedWords[]  = { "apple", "mango", "tiger", "cloud", "stone", "river", "flame", "green", "lemon", "ocean" };
    static const char* kHardWords[] = { "silver", "dragon", "planet", "rocket", "castle", "shadow", "forest", "winter", "knight", "falcon" };
    static const char* kVhWords[]   = { "Orbit", "Prism", "Matrix", "Cipher", "Beacon", "Vortex", "Spark", "Nova", "Pulse", "Zenith" };
    static const char* kNmAdj[]     = { "red", "ice", "gold", "blue", "dark", "fast", "wild", "iron" };
    static const char* kNmNoun[]    = { "fox", "cat", "sun", "owl", "wolf", "star", "gem", "wind" };

    switch (d) {
        case Difficulty::EASY: {
            if (RandRange(0, 1) == 0) {
                return std::to_string(RandRange(1000, 9999));
            }
            const char* w = kEasyWords[RandRange(0, (int)(sizeof(kEasyWords)/sizeof(kEasyWords[0])) - 1)];
            return std::string(w) + std::to_string(RandRange(1, 9));
        }
        case Difficulty::MEDIUM: {
            const char* w = kMedWords[RandRange(0, (int)(sizeof(kMedWords)/sizeof(kMedWords[0])) - 1)];
            return std::string(w) + std::to_string(RandRange(10, 99));
        }
        case Difficulty::HARD: {
            const char* w = kHardWords[RandRange(0, (int)(sizeof(kHardWords)/sizeof(kHardWords[0])) - 1)];
            return std::string(w) + std::to_string(RandRange(100, 999));
        }
        case Difficulty::VERY_HARD: {
            const char* w = kVhWords[RandRange(0, (int)(sizeof(kVhWords)/sizeof(kVhWords[0])) - 1)];
            return std::string(w) + std::to_string(RandRange(10, 99));
        }
        case Difficulty::NIGHTMARE: {
            const char* a = kNmAdj[RandRange(0, (int)(sizeof(kNmAdj)/sizeof(kNmAdj[0])) - 1)];
            const char* n = kNmNoun[RandRange(0, (int)(sizeof(kNmNoun)/sizeof(kNmNoun[0])) - 1)];
            return std::string(a) + std::string(n) + std::to_string(RandRange(10, 99));
        }
    }
    return "cat7";
}

static void EncodeSecret(ChallengeState& st) {
    st.encoded_bytes.clear();
    const std::string& p = st.secret_password;

    if (st.diff == Difficulty::EASY) {
        for (unsigned char c : p) st.encoded_bytes.push_back(c);
    } else if (st.diff == Difficulty::MEDIUM) {
        for (unsigned char c : p) st.encoded_bytes.push_back((uint8_t)(c ^ st.xor_key));
    } else if (st.diff == Difficulty::HARD) {
        for (size_t i = 0; i < p.size(); ++i) {
            uint8_t s1 = (uint8_t)((uint8_t)p[i] ^ st.hard_k1);
            uint8_t s2 = (uint8_t)(s1 + (uint8_t)(i * st.hard_k2));
            st.encoded_bytes.push_back(RotL8(s2, st.hard_rot));
        }
    } else if (st.diff == Difficulty::VERY_HARD) {
        for (size_t i = 0; i < p.size(); ++i) {
            uint8_t x = (uint8_t)((uint8_t)p[i] + st.vm_add);
            x ^= st.vm_xor;
            if (st.vm_swap) x = SwapNibbles(x);
            x ^= (uint8_t)(i * st.vm_step);
            st.encoded_bytes.push_back(x);
        }
    } else {
        uint8_t prev = st.nm_iv;
        for (size_t i = 0; i < p.size(); ++i) {
            uint8_t x = (uint8_t)((uint8_t)p[i] ^ prev);
            x = SwapNibbles(x);
            uint8_t c = (uint8_t)(x + st.nm_round_key[i % 4]);
            st.encoded_bytes.push_back(c);
            prev = c;
        }
    }
}

static void RandomizeParams(ChallengeState& st) {
    // Pick random 4-char ASCII magic token for stack puzzle
    static const char* kMagics[] = { "CAFE", "BEEF", "CODE", "HACK", "PWN!", "ROOT", "BYTE" };
    st.dynamic_magic_str = kMagics[RandRange(0, (int)(sizeof(kMagics)/sizeof(kMagics[0])) - 1)];
    st.dynamic_magic = ((uint32_t)(uint8_t)st.dynamic_magic_str[0])
                     | ((uint32_t)(uint8_t)st.dynamic_magic_str[1] << 8)
                     | ((uint32_t)(uint8_t)st.dynamic_magic_str[2] << 16)
                     | ((uint32_t)(uint8_t)st.dynamic_magic_str[3] << 24);

    st.xor_key  = (uint8_t)RandRange(0x13, 0x7A);
    st.hard_k1  = (uint8_t)RandRange(0x15, 0x6F);
    st.hard_k2  = (uint8_t)RandRange(2, 9);
    st.hard_rot = (uint8_t)RandRange(1, 5);

    st.vm_add   = (uint8_t)RandRange(3, 29);
    st.vm_xor   = (uint8_t)RandRange(0x21, 0x7E);
    st.vm_swap  = true;
    st.vm_step  = (uint8_t)RandRange(3, 11);

    st.nm_iv = (uint8_t)RandRange(0x11, 0xEE);
    for (int i = 0; i < 4; ++i) {
        st.nm_round_key[i] = (uint8_t)RandRange(0x05, 0x7F);
    }
}

void InitChallenge(ChallengeState& st, Difficulty d) {
    st.diff = d;
    st.attempts = 0;
    st.hint_step = 0;
    st.unlocked = false;
    st.rekeyed_warning = false;
    st.last_input.clear();

    std::memset(&st.stack_frame, 0, sizeof(st.stack_frame));
    std::memcpy(st.stack_frame.input_buf, "................", 16);
    st.stack_frame.is_authenticated = 0x00000000;
    st.stack_frame.debug_flag       = 0x00000000;
    st.stack_frame.magic_token      = 0x0000DEAD;

    RandomizeParams(st);
    st.secret_password = GeneratePasswordForDifficulty(d);
    EncodeSecret(st);

    st.last_trace = L"// Chưa có lượt thử nào.\r\n"
                    L"// Hãy phân tích Nhân / RAM / ASM ở các tab bên trái,\r\n"
                    L"// sau đó nhập mật khẩu hoặc payload vào khung bên phải.";
}

GuessResult EvaluateGuess(ChallengeState& st, const std::string& input) {
    GuessResult res;
    if (input == "Banana") {
        res.is_emergency_exit = true;
        res.passed = true;
        res.summary = L"PASS KHẨN CẤP 'Banana' ĐƯỢC KÍCH HOẠT! Đang thoát ứng dụng...";
        return res;
    }

    st.attempts++;
    st.last_input = input;
    st.rekeyed_warning = false;

    std::memset(&st.stack_frame, 0, sizeof(st.stack_frame));
    st.stack_frame.magic_token = 0x0000DEAD;

    std::wstringstream trace;
    trace << L"====================================================================\r\n";
    trace << L"  NHẬT KÝ THỰC THI - LẦN THỬ #" << st.attempts << L" (" << DifficultyShort(st.diff) << L")\r\n";
    trace << L"====================================================================\r\n";
    trace << L"Input (" << input.size() << L" bytes): \"" << Utf8ToWide(input) << L"\"\r\n";
    trace << L"Hex: ";
    for (unsigned char c : input) {
        wchar_t hb[8];
        swprintf(hb, 8, L"%02X ", c);
        trace << hb;
    }
    trace << L"\r\n\r\n";

    if (st.diff == Difficulty::EASY) {
        size_t copyLen = (std::min)(input.size(), sizeof(SimulatedStackFrame));
        std::memcpy(&st.stack_frame, input.data(), copyLen);

        if (input == st.secret_password) {
            res.passed = true;
            res.summary = L"CHÍNH XÁC! Bạn đã tìm đúng key ngẫu nhiên \"" + Utf8ToWide(st.secret_password) + L"\"!";
            trace << L"[OK] strcmp(input, SECRET_KEY) == 0 -> PASS!\r\n";
        } else if (input.find("dev_backdoor") != std::string::npos) {
            res.passed = true;
            st.stack_frame.is_authenticated = 1;
            res.summary = L"BYPASS (Lỗ hổng Backdoor \"dev_backdoor\")!";
            trace << L"[VULN] strstr(input, \"dev_backdoor\") != NULL -> PASS!\r\n";
        } else if (input.size() > 16 && st.stack_frame.is_authenticated != 0) {
            res.passed = true;
            res.summary = L"BYPASS (Lỗ hổng Buffer Overflow ghi đè is_authenticated)!";
            trace << L"[VULN] Tràn bộ đệm (>16 bytes) -> is_authenticated != 0 -> PASS!\r\n";
        } else if (input.size() >= 2 && std::strncmp(input.c_str(), st.secret_password.c_str(), input.size()) == 0) {
            res.passed = true;
            res.summary = L"BYPASS (Lỗ hổng strncmp chỉ kiểm tra " + std::to_wstring(input.size()) + L" ký tự đầu)!";
            trace << L"[VULN] strncmp khớp tiền tố -> PASS!\r\n";
        } else {
            res.summary = L"Sai rồi! Xem tab [1. Nhân / Mã nguồn] hoặc [2. RAM & Hex Dump] bên trái.";
            trace << L"[FAIL] Không khớp key và chưa kích hoạt lỗ hổng nào.\r\n";
        }
    } else if (st.diff == Difficulty::MEDIUM) {
        size_t copyLen = (std::min)(input.size(), (size_t)24);
        std::memcpy(&st.stack_frame, input.data(), copyLen);

        if (input.rfind("DEBUG=1", 0) == 0) {
            st.stack_frame.debug_flag = 0x31333337;
            res.passed = true;
            res.summary = L"BYPASS (Kích hoạt DEBUG=1)!";
            trace << L"[VULN] DEBUG=1 -> debug_flag = 0x31333337 -> PASS!\r\n";
        } else if (st.stack_frame.debug_flag == 0x31333337) {
            res.passed = true;
            res.summary = L"BYPASS (Ghi đè debug_flag = 0x31333337 trên RAM)!";
            trace << L"[VULN] debug_flag trên Stack Frame bị ghi đè 0x31333337 -> PASS!\r\n";
        } else {
            size_t n = st.encoded_bytes.size();
            size_t matched = 0;
            trace << L"[STEP] Kiểm tra XOR với 0x" << std::hex << (int)st.xor_key << std::dec << L":\r\n";
            for (size_t i = 0; i < n; ++i) {
                uint8_t got = (i < input.size()) ? (uint8_t)input[i] : 0;
                uint8_t gotXor = (uint8_t)(got ^ st.xor_key);
                wchar_t line[128];
                swprintf(line, 128, L"  i=%zu: input=0x%02X -> ^0x%02X = 0x%02X (cần 0x%02X)",
                         i, got, st.xor_key, gotXor, st.encoded_bytes[i]);
                trace << line;
                if (i < input.size() && gotXor == st.encoded_bytes[i]) {
                    trace << L" [OK]\r\n";
                    matched++;
                } else {
                    trace << L" [SAI]\r\n";
                    break;
                }
            }
            if (matched == n && input.size() == n) {
                res.passed = true;
                res.summary = L"CHÍNH XÁC! Bạn đã giải mã XOR thành công: \"" + Utf8ToWide(st.secret_password) + L"\"!";
            } else {
                res.summary = L"Sai! [Side-Channel Leak]: Khớp " + std::to_wstring(matched) + L"/" + std::to_wstring(n) + L" ký tự đầu.";
            }
        }
    } else if (st.diff == Difficulty::HARD) {
        size_t copyLen = (std::min)(input.size(), sizeof(SimulatedStackFrame));
        std::memcpy(&st.stack_frame, input.data(), copyLen);

        if (st.stack_frame.magic_token == st.dynamic_magic) {
            res.passed = true;
            res.summary = L"BYPASS! Bạn đã ghi đè đúng magic_token (" + Utf8ToWide(st.dynamic_magic_str) + L") ở byte 24..27!";
            trace << L"[VULN] magic_token == 0x" << std::hex << st.dynamic_magic << std::dec << L" -> STACK BYPASS!\r\n";
        } else {
            size_t n = st.encoded_bytes.size();
            trace << L"[STEP] Kết quả biến đổi (ROTL((ch ^ k1) + i*k2, rot)):\r\n";
            bool allOk = (input.size() == n);
            for (size_t i = 0; i < input.size() && i < n; ++i) {
                uint8_t s1 = (uint8_t)((uint8_t)input[i] ^ st.hard_k1);
                uint8_t s2 = (uint8_t)(s1 + (uint8_t)(i * st.hard_k2));
                uint8_t v  = RotL8(s2, st.hard_rot);
                wchar_t line[128];
                swprintf(line, 128, L"  i=%zu: out=0x%02X | target=0x%02X\r\n", i, v, st.encoded_bytes[i]);
                trace << line;
                if (v != st.encoded_bytes[i]) allOk = false;
            }
            if (input.size() != n) {
                trace << L"  Độ dài hiện tại: " << input.size() << L" (Target dài " << n << L" ký tự)\r\n";
                allOk = false;
            }
            if (allOk) {
                res.passed = true;
                res.summary = L"XUẤT SẮC! Bạn đã dịch ngược hàm mã hóa mức KHÓ: \"" + Utf8ToWide(st.secret_password) + L"\"!";
            } else {
                res.summary = L"Chưa đúng! Tự tính ngược từ TARGET_BYTES trong Tab 1/2/3.";
            }
        }
    } else if (st.diff == Difficulty::VERY_HARD) {
        size_t copyLen = (std::min)(input.size(), sizeof(SimulatedStackFrame));
        std::memcpy(&st.stack_frame, input.data(), copyLen);

        // Secret VM checksum overflow bypass only if exact dynamic_magic at offset 24..27 AND debug_flag == 0x564D5F31 ("1_MV")
        if (st.stack_frame.debug_flag == 0x315F4D56 && st.stack_frame.magic_token == st.dynamic_magic) {
            res.passed = true;
            res.summary = L"BYPASS VM! Bạn đã ghép đúng cả debug_flag ('VM_1') và magic_token!";
            trace << L"[VM-EXPLOIT] Dual guard bypass -> HALT(SUCCESS)\r\n";
        } else {
            size_t n = st.encoded_bytes.size();
            trace << L"[VM TRACE] Thực thi từng byte qua Custom VM:\r\n";
            bool allOk = (input.size() == n);
            for (size_t i = 0; i < input.size() && i < n; ++i) {
                uint8_t r0 = (uint8_t)input[i];
                r0 = (uint8_t)(r0 + st.vm_add);
                r0 ^= st.vm_xor;
                if (st.vm_swap) r0 = SwapNibbles(r0);
                r0 ^= (uint8_t)(i * st.vm_step);
                wchar_t line[128];
                swprintf(line, 128, L"  PC=%02zu | R0_OUT=0x%02X | CMP_MEM=0x%02X | ZF=%d\r\n",
                         i, r0, st.encoded_bytes[i], (r0 == st.encoded_bytes[i]) ? 1 : 0);
                trace << line;
                if (r0 != st.encoded_bytes[i]) allOk = false;
            }
            if (input.size() != n) {
                trace << L"  [VM ERR] Sai độ dài input (" << input.size() << L" != " << n << L")\r\n";
                allOk = false;
            }
            if (allOk) {
                res.passed = true;
                res.summary = L"ĐỈNH CAO! Bạn đã dịch ngược Custom VM Bytecode: \"" + Utf8ToWide(st.secret_password) + L"\"!";
            } else {
                res.summary = L"VM trả về FAIL (ZF=0). Xem [3. Bytecode / ASM] để giải ngược!";
            }
        }
    } else {
        // NIGHTMARE
        size_t copyLen = (std::min)(input.size(), sizeof(SimulatedStackFrame));
        std::memcpy(&st.stack_frame, input.data(), copyLen);

        size_t n = st.encoded_bytes.size();
        bool allOk = (input.size() == n);
        uint8_t prev = st.nm_iv;
        trace << L"[NIGHTMARE CBC-CHAIN] IV = 0x" << std::hex << (int)st.nm_iv << std::dec << L"\r\n";

        int stage1Ok = 0;
        for (size_t i = 0; i < input.size() && i < n; ++i) {
            uint8_t x = (uint8_t)((uint8_t)input[i] ^ prev);
            x = SwapNibbles(x);
            uint8_t c = (uint8_t)(x + st.nm_round_key[i % 4]);
            if (c == st.encoded_bytes[i]) stage1Ok++;
            else allOk = false;
            prev = c; // Chained!
        }
        trace << L"  -> Độ dài: " << input.size() << L"/" << n << L"\r\n";
        trace << L"  -> Số byte khớp chuỗi CBC: " << stage1Ok << L"/" << n << L"\r\n";
        trace << L"  -> Lượt còn lại trước khi Anti-Bruteforce đổi key: "
              << (std::max)(0, st.nm_max_attempts - st.attempts) << L"\r\n";

        if (allOk) {
            res.passed = true;
            res.summary = L"HUYỀN THOẠI! Bạn đã phá giải mức ÁC MỘNG: \"" + Utf8ToWide(st.secret_password) + L"\"!";
        } else if (st.attempts >= st.nm_max_attempts) {
            // Re-key!
            RandomizeParams(st);
            st.secret_password = GeneratePasswordForDifficulty(Difficulty::NIGHTMARE);
            EncodeSecret(st);
            st.attempts = 0;
            st.rekeyed_warning = true;
            res.rekeyed = true;
            res.summary = L"ANTI-BRUTEFORCE KÍCH HOẠT! Quá 12 lần sai -> Toàn bộ Key & Cipher đã tự xoay mới!";
            trace << L"\r\n[ALERT] ANTI-BRUTEFORCE TRIGGERED! Key & IV mới đã được sinh lại!\r\n";
        } else {
            res.summary = L"Sai! (Còn " + std::to_wstring(st.nm_max_attempts - st.attempts) + L" lượt trước khi tự đổi key)";
        }
    }

    if (res.passed) st.unlocked = true;
    st.last_trace = trace.str();
    return res;
}

std::wstring BuildCoreSourceText(const ChallengeState& st) {
    std::wstringstream ss;
    ss << L"====================================================================\r\n";
    ss << L"  NHÂN CỦA APP (APP CORE) - CẤP ĐỘ: " << DifficultyName(st.diff) << L"\r\n";
    ss << L"  Phân tích mã nguồn / bộ nhớ bên dưới để tìm mật khẩu ngẫu nhiên!\r\n";
    ss << L"====================================================================\r\n\r\n";

    if (st.diff == Difficulty::EASY) {
        ss << L"// [CẤP 1: DỄ] Key sinh ngẫu nhiên và lưu trực tiếp + nhiều lỗ hổng\r\n"
           << L"struct AuthFrame {\r\n"
           << L"    char     input_buf[16];     // +0x00\r\n"
           << L"    uint32_t is_authenticated;  // +0x10\r\n"
           << L"    uint32_t debug_flag;        // +0x14\r\n"
           << L"};\r\n\r\n"
           << L"const char* SECRET_KEY = \"" << Utf8ToWide(st.secret_password) << L"\";\r\n\r\n"
           << L"bool verify_easy(const char* in) {\r\n"
           << L"    AuthFrame f = {0};\r\n"
           << L"    strcpy(f.input_buf, in); // [BUG 1] Không kiểm tra tràn > 16 bytes\r\n"
           << L"    if (strstr(in, \"dev_backdoor\")) return true; // [BUG 2] Backdoor\r\n"
           << L"    if (strlen(in) >= 2 && strncmp(in, SECRET_KEY, strlen(in)) == 0)\r\n"
           << L"        return true;         // [BUG 3] So sánh tiền tố\r\n"
           << L"    if (f.is_authenticated != 0) return true;\r\n"
           << L"    return strcmp(in, SECRET_KEY) == 0;\r\n"
           << L"}\r\n";
    } else if (st.diff == Difficulty::MEDIUM) {
        wchar_t xbuf[16];
        swprintf(xbuf, 16, L"0x%02X", st.xor_key);
        ss << L"// [CẤP 2: TRUNG BÌNH] Key bị mã hóa XOR ngẫu nhiên mỗi lượt chơi\r\n"
           << L"// Không lưu bản rõ trong code hay RAM!\r\n"
           << L"const uint8_t XOR_KEY = " << xbuf << L";\r\n"
           << L"const uint8_t ENCODED[" << st.encoded_bytes.size() << L"] = { ";
        for (size_t i = 0; i < st.encoded_bytes.size(); ++i) {
            wchar_t hb[16];
            swprintf(hb, 16, L"0x%02X%ls", st.encoded_bytes[i], (i + 1 < st.encoded_bytes.size()) ? L", " : L"");
            ss << hb;
        }
        ss << L" };\r\n\r\n"
           << L"bool verify_medium(const char* in) {\r\n"
           << L"    AuthFrame f = {0};\r\n"
           << L"    memcpy(&f, in, min(strlen(in), 24));\r\n"
           << L"    if (strncmp(in, \"DEBUG=1\", 7) == 0) f.debug_flag = 0x31333337;\r\n"
           << L"    if (f.debug_flag == 0x31333337) return true;\r\n\r\n"
           << L"    for (size_t i = 0; i < sizeof(ENCODED); i++) {\r\n"
           << L"        if ((uint8_t)(in[i] ^ XOR_KEY) != ENCODED[i])\r\n"
           << L"            return false; // Rò rỉ số byte khớp đầu tiên\r\n"
           << L"    }\r\n"
           << L"    return strlen(in) == sizeof(ENCODED);\r\n"
           << L"}\r\n";
    } else if (st.diff == Difficulty::HARD) {
        wchar_t params[128];
        swprintf(params, 128, L"k1=0x%02X, k2=%u, rot=%u, magic=0x%08X",
                 st.hard_k1, st.hard_k2, st.hard_rot, st.dynamic_magic);
        ss << L"// [CẤP 3: KHÓ] Obfuscated C + Bit Rotation + Stack Magic Token\r\n"
           << L"#define _X(a,b) ((uint8_t)((a)^(b)))\r\n"
           << L"#define _A(a,b) ((uint8_t)((a)+(b)))\r\n"
           << L"#define _R(v,n) ((uint8_t)(((v)<<(n))|((v)>>(8-(n)))))\r\n\r\n"
           << L"// Tham số phiên: " << params << L"\r\n"
           << L"static const uint8_t _T[" << st.encoded_bytes.size() << L"] = { ";
        for (size_t i = 0; i < st.encoded_bytes.size(); ++i) {
            wchar_t hb[16];
            swprintf(hb, 16, L"0x%02X%ls", st.encoded_bytes[i], (i + 1 < st.encoded_bytes.size()) ? L", " : L"");
            ss << hb;
        }
        ss << L" };\r\n\r\n"
           << L"int _chk(const uint8_t* p, size_t len) {\r\n"
           << L"    AuthFrame f; f.magic_token = 0x0000DEAD;\r\n"
           << L"    memcpy(&f, p, min(len, sizeof(AuthFrame)));\r\n"
           << L"    if (f.magic_token == 0x" << std::hex << st.dynamic_magic << std::dec << L") return 1;\r\n"
           << L"    if (len != sizeof(_T)) return 0;\r\n"
           << L"    for (size_t i = 0; i < sizeof(_T); i++) {\r\n"
           << L"        uint8_t q = _R(_A(_X(*(p+i), " << (int)st.hard_k1 << L"), (uint8_t)(i*" << (int)st.hard_k2 << L")), " << (int)st.hard_rot << L");\r\n"
           << L"        if (q != _T[i]) return 0;\r\n"
           << L"    }\r\n"
           << L"    return 1;\r\n"
           << L"}\r\n";
    } else if (st.diff == Difficulty::VERY_HARD) {
        ss << L"// [CẤP 4: RẤT KHÓ] MÃ NGUỒN ĐÃ BỊ MÃ HÓA!\r\n"
           << L"// Kernel kiểm tra chạy trên Custom Stack-VM riêng biệt.\r\n"
           << L"// Hãy mở tab [3. Bytecode / ASM] để đọc tập lệnh VM\r\n"
           << L"// và mở tab [2. RAM & Hex Dump] để lấy bảng TARGET_MEM!\r\n\r\n"
           << L"__encrypted_blob_0x44A0:\r\n"
           << L"  7F 45 4C 46 9A C3 19 E8 55 01 90 90 48 89 E5 31\r\n"
           << L"  C0 48 83 EC 20 8B 45 FC 0F B6 04 02 34 55 C3 00\r\n"
           << L"  (Protected by CipherVM-Shield v2 - No Plain Source Available)\r\n\r\n"
           << L"// Bypass ẩn (cần 2 điều kiện cùng lúc trong AuthFrame):\r\n"
           << L"//   offset +0x14 (debug_flag)  == 0x315F4D56 ('VM_1')\r\n"
           << L"//   offset +0x18 (magic_token) == 0x" << std::hex << st.dynamic_magic << std::dec << L"\r\n";
    } else {
        ss << L"// [CẤP 5: ÁC MỘNG] CORE STRIPPED & ANTI-BRUTEFORCE ACTIVE!\r\n"
           << L"// ---------------------------------------------------------------\r\n"
           << L"// CẢNH BÁO: Sau " << st.nm_max_attempts << L" lần sai, toàn bộ Key, IV và RoundKey\r\n"
           << L"// sẽ TỰ ĐỘNG XOAY MỚI (không thể brute-force mò bừa)!\r\n"
           << L"// ---------------------------------------------------------------\r\n"
           << L"// Thuật toán: CBC-XOR -> SwapNibbles -> Add RoundKey[i % 4]\r\n"
           << L"// Dữ liệu mật mã nằm trong [2. RAM & Hex Dump] và [3. Bytecode / ASM].\r\n"
           << L"// Không có backdoor đơn giản ở chế độ này!\r\n\r\n"
           << L"__stripped_section__:\r\n"
           << L"  [REDACTED] 0xDEADBEEF 0xCAFEBABE [ENCRYPTED KERNEL]\r\n"
           << L"  Pass khẩn cấp duy nhất của hệ thống vẫn luôn hoạt động.\r\n";
    }
    return ss.str();
}

std::wstring BuildMemoryDumpText(const ChallengeState& st) {
    std::wstringstream ss;
    ss << L"====================================================================\r\n";
    ss << L"  RAM & HEX DUMP (Live Stack Frame + Key Tables)\r\n";
    ss << L"====================================================================\r\n\r\n";

    ss << L"[1] LIVE AuthFrame (28 bytes):\r\n";
    const uint8_t* raw = reinterpret_cast<const uint8_t*>(&st.stack_frame);
    for (size_t off = 0; off < sizeof(SimulatedStackFrame); off += 16) {
        wchar_t line[128];
        std::wstring hexPart, asciiPart;
        for (size_t j = 0; j < 16; ++j) {
            if (off + j < sizeof(SimulatedStackFrame)) {
                uint8_t b = raw[off + j];
                wchar_t hb[8];
                swprintf(hb, 8, L"%02X ", b);
                hexPart += hb;
                asciiPart += (b >= 32 && b <= 126) ? (wchar_t)b : L'.';
            } else {
                hexPart += L"   ";
                asciiPart += L' ';
            }
        }
        swprintf(line, 128, L"  +0x%02zX: %-48ls | %ls\r\n", off, hexPart.c_str(), asciiPart.c_str());
        ss << line;
    }

    wchar_t flagsBuf[256];
    swprintf(flagsBuf, 256,
        L"  -> is_authenticated (+0x10) : 0x%08X\r\n"
        L"  -> debug_flag       (+0x14) : 0x%08X\r\n"
        L"  -> magic_token      (+0x18) : 0x%08X\r\n\r\n",
        st.stack_frame.is_authenticated,
        st.stack_frame.debug_flag,
        st.stack_frame.magic_token);
    ss << flagsBuf;

    ss << L"[2] BỘ NHỚ DỮ LIỆU ĐỘNG CỦA CẤP ĐỘ HIỆN TẠI:\r\n";
    ss << L"--------------------------------------------------------------------\r\n";
    ss << L"  Độ dài mật khẩu mục tiêu : " << st.encoded_bytes.size() << L" bytes\r\n";
    ss << L"  TARGET_BYTES (Hex)       : ";
    for (uint8_t b : st.encoded_bytes) {
        wchar_t hb[8];
        swprintf(hb, 8, L"%02X ", b);
        ss << hb;
    }
    ss << L"\r\n";

    if (st.diff == Difficulty::EASY) {
        ss << L"  .rdata SECRET_KEY        : \"" << Utf8ToWide(st.secret_password) << L"\"\r\n";
    } else if (st.diff == Difficulty::MEDIUM) {
        wchar_t xb[16];
        swprintf(xb, 16, L"0x%02X", st.xor_key);
        ss << L"  .data XOR_KEY            : " << xb << L"\r\n";
    } else if (st.diff == Difficulty::HARD) {
        wchar_t b[128];
        swprintf(b, 128, L"k1=0x%02X, k2=%u, rot_left=%u, magic=0x%08X",
                 st.hard_k1, st.hard_k2, st.hard_rot, st.dynamic_magic);
        ss << L"  .rodata PARAMS           : " << b << L"\r\n";
    } else if (st.diff == Difficulty::VERY_HARD) {
        wchar_t b[128];
        swprintf(b, 128, L"ADD=0x%02X (%u), XOR=0x%02X, SWAP_NIB=%ls, STEP_XOR=i*%u",
                 st.vm_add, st.vm_add, st.vm_xor, st.vm_swap ? L"TRUE" : L"FALSE", st.vm_step);
        ss << L"  VM_CONST_POOL (0x40F000) : " << b << L"\r\n";
    } else {
        wchar_t b[160];
        swprintf(b, 160, L"IV = 0x%02X  |  ROUND_KEY[4] = { 0x%02X, 0x%02X, 0x%02X, 0x%02X }",
                 st.nm_iv, st.nm_round_key[0], st.nm_round_key[1], st.nm_round_key[2], st.nm_round_key[3]);
        ss << L"  CRYPTO_STATE (0x40F010)  : " << b << L"\r\n";
        ss << L"  ANTI_BRUTEFORCE_COUNT    : " << st.attempts << L" / " << st.nm_max_attempts << L"\r\n";
    }
    return ss.str();
}

std::wstring BuildAsmViewText(const ChallengeState& st) {
    std::wstringstream ss;
    ss << L"====================================================================\r\n";
    ss << L"  DISASSEMBLY / VM BYTECODE VIEW (" << DifficultyShort(st.diff) << L")\r\n";
    ss << L"====================================================================\r\n\r\n";

    if (st.diff == Difficulty::EASY || st.diff == Difficulty::MEDIUM) {
        ss << L"00401000: push ebp\r\n"
           << L"00401001: mov  ebp, esp\r\n"
           << L"00401003: sub  esp, 0x1C        ; cap phat AuthFrame (28 bytes)\r\n"
           << L"00401006: call verify_input\r\n"
           << L"0040100B: test eax, eax\r\n"
           << L"0040100D: jnz  0x00401020       ; -> ACCESS GRANTED\r\n"
           << L"0040100F: xor  eax, eax         ; -> ACCESS DENIED\r\n";
    } else if (st.diff == Difficulty::HARD) {
        wchar_t b[256];
        swprintf(b, 256,
            L"; Ham bien doi nguoc can giai: ch = (ROTR(TARGET[i], %u) - i*%u) ^ 0x%02X\r\n"
            L"00402000: xor  ecx, ecx         ; i = 0\r\n"
            L"00402002: cmp  ecx, %zu          ; len == %zu?\r\n"
            L"00402005: jae  0x00402030\r\n"
            L"00402007: movzx eax, byte ptr [esi + ecx]\r\n"
            L"0040200B: xor  al, 0x%02X         ; k1\r\n"
            L"0040200D: imul edx, ecx, %u     ; i * k2\r\n"
            L"00402010: add  al, dl\r\n"
            L"00402012: rol  al, %u           ; rot left %u bits\r\n"
            L"00402015: cmp  al, byte ptr [TARGET + ecx]\r\n"
            L"0040201B: jne  FAIL\r\n"
            L"0040201D: inc  ecx\r\n"
            L"0040201E: jmp  0x00402002\r\n",
            st.hard_rot, st.hard_k2, st.hard_k1,
            st.encoded_bytes.size(), st.encoded_bytes.size(),
            st.hard_k1, st.hard_k2, st.hard_rot, st.hard_rot);
        ss << b;
    } else if (st.diff == Difficulty::VERY_HARD) {
        wchar_t b[512];
        swprintf(b, 512,
            L"; CipherVM v2 Bytecode (Do dai input = %zu bytes)\r\n"
            L"; Quy trinh xuoi:\r\n"
            L"  00: LOOP_INIT  R1, 0, %zu\r\n"
            L"  01: LOAD_CHAR  R0, [IN + R1]\r\n"
            L"  02: ADD_IMM8   R0, 0x%02X       ; R0 = (R0 + %u) & 0xFF\r\n"
            L"  03: XOR_IMM8   R0, 0x%02X       ; R0 = R0 ^ 0x%02X\r\n"
            L"  04: SWAP_NIB   R0             ; doi 4 bit cao <-> 4 bit thap\r\n"
            L"  05: MUL_ADD    R2, R1, %u     ; R2 = (i * %u) & 0xFF\r\n"
            L"  06: XOR_REG    R0, R2         ; R0 = R0 ^ R2\r\n"
            L"  07: CMP_MEM    R0, [TARGET + R1]\r\n"
            L"  08: JNZ        VM_FAIL\r\n"
            L"  09: LOOP_NEXT  R1, 01\r\n"
            L"  10: HALT_OK\r\n\r\n"
            L"; Cong thuc giai nguoc cho tung i (0..%zu):\r\n"
            L";   t = (TARGET[i] ^ (i*%u))\r\n"
            L";   t = SWAP_NIB(t)\r\n"
            L";   t = t ^ 0x%02X\r\n"
            L";   ch = (t - %u) & 0xFF\r\n",
            st.encoded_bytes.size(), st.encoded_bytes.size(),
            st.vm_add, st.vm_add,
            st.vm_xor, st.vm_xor,
            st.vm_step, st.vm_step,
            st.encoded_bytes.size() - 1,
            st.vm_step, st.vm_xor, st.vm_add);
        ss << b;
    } else {
        wchar_t b[512];
        swprintf(b, 512,
            L"; NIGHTMARE PIPELINE (CBC-XOR + NibbleSwap + RoundKey[4])\r\n"
            L"; IV = 0x%02X | RK = { 0x%02X, 0x%02X, 0x%02X, 0x%02X }\r\n\r\n"
            L"  prev = IV\r\n"
            L"  for i in 0 .. %zu:\r\n"
            L"      x  = input[i] ^ prev\r\n"
            L"      x  = ((x & 0x0F) << 4) | ((x & 0xF0) >> 4)\r\n"
            L"      c  = (x + RK[i %% 4]) & 0xFF\r\n"
            L"      require(c == TARGET[i])\r\n"
            L"      prev = c\r\n\r\n"
            L"; Huong dan giai nguoc (giai tung byte tu i=0 tro di):\r\n"
            L";   1. x = (TARGET[i] - RK[i %% 4]) & 0xFF\r\n"
            L";   2. x = SWAP_NIB(x)\r\n"
            L";   3. ch = x ^ prev   (i=0 thi prev=IV; i>0 thi prev=TARGET[i-1])\r\n",
            st.nm_iv, st.nm_round_key[0], st.nm_round_key[1], st.nm_round_key[2], st.nm_round_key[3],
            st.encoded_bytes.size() - 1);
        ss << b;
    }
    return ss.str();
}

std::wstring BuildHintText(ChallengeState& st) {
    if (st.hint_step < 3) st.hint_step++;

    if (st.diff == Difficulty::EASY) {
        if (st.hint_step == 1) return L"[Gợi ý 1/3] Nhìn dòng SECRET_KEY ở Tab 1 hoặc .rdata ở Tab 2.";
        if (st.hint_step == 2) return L"[Gợi ý 2/3] Lỗ hổng: Gõ \"dev_backdoor\", nhập > 16 ký tự, hoặc gõ 2 ký tự đầu của key.";
        return L"[Gợi ý 3/3] Key phiên này là \"" + Utf8ToWide(st.secret_password) + L"\".";
    }
    if (st.diff == Difficulty::MEDIUM) {
        if (st.hint_step == 1) return L"[Gợi ý 1/3] Lấy từng byte trong ENCODED XOR với XOR_KEY (dùng Công cụ giải mã nhanh bên dưới!).";
        if (st.hint_step == 2) return L"[Gợi ý 2/3] Hoặc gõ \"DEBUG=1\" để kích hoạt nhánh bypass.";
        return L"[Gợi ý 3/3] Mật khẩu dạng <từ tiếng Anh đơn giản><2 chữ số>, độ dài " + std::to_wstring(st.encoded_bytes.size()) + L" ký tự.";
    }
    if (st.diff == Difficulty::HARD) {
        if (st.hint_step == 1) return L"[Gợi ý 1/3] Mở Tab [3. Bytecode / ASM] để xem công thức giải ngược từng bước.";
        if (st.hint_step == 2) return L"[Gợi ý 2/3] Hoặc dùng Stack Overflow: nhập 24 ký tự bất kỳ + \"" + Utf8ToWide(st.dynamic_magic_str) + L"\" (tổng 28 ký tự).";
        return L"[Gợi ý 3/3] Ký tự đầu tiên: TARGET[0]=0x" + [&]() {
            wchar_t hb[8]; swprintf(hb, 8, L"%02X", st.encoded_bytes[0]); return std::wstring(hb);
        }() + L" -> xoay phải " + std::to_wstring(st.hard_rot) + L" bit rồi XOR với k1.";
    }
    if (st.diff == Difficulty::VERY_HARD) {
        if (st.hint_step == 1) return L"[Gợi ý 1/3] Đọc công thức ngược ở cuối Tab [3. Bytecode / ASM] và lấy TARGET ở Tab 2.";
        if (st.hint_step == 2) return L"[Gợi ý 2/3] Mật khẩu gồm 1 từ viết hoa chữ cái đầu + 2 chữ số (ví dụ kiểu Orbit74).";
        return L"[Gợi ý 3/3] Hoặc ghi 20 ký tự rác + \"VM_1\" + \"" + Utf8ToWide(st.dynamic_magic_str) + L"\" (28 bytes) để qua 2 lớp bảo vệ.";
    }
    // Nightmare
    if (st.hint_step == 1) return L"[Ác Mộng 1/3] Mật khẩu dạng <tính từ><danh từ><2 số> (chữ thường, ví dụ kiểu redfox42).";
    if (st.hint_step == 2) return L"[Ác Mộng 2/3] Giải byte đầu: lấy TARGET[0] - RK[0] (mod 256), đảo 2 nibble, rồi XOR với IV.";
    return L"[Ác Mộng 3/3] Từ byte i>=1 trở đi, prev chính là TARGET[i-1]! (Nhập \"Banana\" bất kỳ lúc nào để thoát khẩn cấp).";
}
