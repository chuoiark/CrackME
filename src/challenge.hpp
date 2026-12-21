#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class Difficulty {
    EASY      = 0,
    MEDIUM    = 1,
    HARD      = 2,
    VERY_HARD = 3,
    NIGHTMARE = 4
};

enum class LeftTab {
    CORE_SOURCE = 0,
    MEMORY_DUMP = 1,
    ASM_VIEW    = 2,
    LIVE_TRACE  = 3
};

struct SimulatedStackFrame {
    char     input_buf[16];
    uint32_t is_authenticated;
    uint32_t debug_flag;
    uint32_t magic_token;
};

struct ChallengeState {
    Difficulty diff = Difficulty::EASY;
    std::string secret_password; // Dynamically generated (never shown in Hard+)

    // Dynamic parameters per run
    uint8_t  xor_key = 0x2A;
    uint8_t  hard_k1 = 0x33;
    uint8_t  hard_k2 = 3;
    uint8_t  hard_rot = 1;
    uint32_t dynamic_magic = 0x45464143; // 4 ASCII bytes
    std::string dynamic_magic_str = "CAFE";

    // Very Hard (VM) params
    uint8_t  vm_add = 7;
    uint8_t  vm_xor = 0x55;
    bool     vm_swap = true;
    uint8_t  vm_step = 5;

    // Nightmare (CBC + NibbleSwap + RoundKey) params
    uint8_t  nm_iv = 0xA5;
    uint8_t  nm_round_key[4] = { 0x13, 0x27, 0x31, 0x09 };
    int      nm_max_attempts = 12;

    std::vector<uint8_t> encoded_bytes;

    // Runtime state
    int      attempts = 0;
    int      hint_step = 0;
    bool     unlocked = false;
    bool     rekeyed_warning = false;
    std::string  last_input;
    std::wstring last_trace;
    SimulatedStackFrame stack_frame{};
};

struct GuessResult {
    bool is_emergency_exit = false;
    bool passed = false;
    bool rekeyed = false;
    std::wstring summary;
};

const wchar_t* DifficultyName(Difficulty d);
const wchar_t* DifficultyShort(Difficulty d);

void InitChallenge(ChallengeState& st, Difficulty d);
GuessResult EvaluateGuess(ChallengeState& st, const std::string& input);

std::wstring BuildCoreSourceText(const ChallengeState& st);
std::wstring BuildMemoryDumpText(const ChallengeState& st);
std::wstring BuildAsmViewText(const ChallengeState& st);
std::wstring BuildHintText(ChallengeState& st);

std::wstring Utf8ToWide(const std::string& s);
std::string  WideToUtf8(const std::wstring& w);
