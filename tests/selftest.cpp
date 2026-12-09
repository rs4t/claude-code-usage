// Self-test for the parsers and session rules in claude-code-usage.wh.cpp.
// Build with Windhawk's compiler (from the repo root):
//   clang++ -x c++ -std=c++23 -target x86_64-w64-mingw32 -DUNICODE -D_UNICODE
//     -DWH_MOD -DWH_EDITING -include windhawk_api.h -static
//     tests/selftest.cpp -o selftest.exe -ld2d1 -ldwrite -ldwmapi -lwinhttp
//     -lshell32 -luser32 -ladvapi32 -lgdi32 -luuid
// WH_EDITING turns the Windhawk API into stubs, so the whole mod links as a
// console program and only main() below runs.
#include <cassert>

#include "../claude-code-usage.wh.cpp"

int main() {
    HookEvent e;
    std::string ev =
        R"({"session_id":"s1","transcript_path":"x","cwd":"C:\\code\\my \"app\"\\",)"
        R"("hook_event_name":"Notification","notification_type":"permission_prompt","message":"cut)";
    assert(ParseHookEvent(ev, e));
    assert(e.sessionId == "s1" && e.event == "Notification");
    assert(e.cwd == "C:\\code\\my \"app\"\\");
    assert(!ApplyHookEvent(e, 1000));
    assert(g_sessions["s1"].name == L"my \"app\"");
    assert(OverallState() == State::Waiting);

    // Escaped key inside a nested string must not match.
    HookEvent e2;
    assert(!ParseHookEvent(R"({"tool_input":"\"session_id\":\"x\""})", e2));

    HookEvent post{"s1", "PostToolUse", "", ""};
    ApplyHookEvent(post, 2000);
    assert(g_sessions["s1"].state == State::Working);
    HookEvent stop{"s1", "Stop", "", ""};
    assert(ApplyHookEvent(stop, 3000));
    assert(OverallState() == State::Done);
    assert(ListedSessions(3000).size() == 1);

    // Clicking the widget hides the done badge but keeps the list entry.
    g_doneSeenTick = 3500;
    assert(OverallState() == State::Idle);
    assert(ListedSessions(4000).size() == 1);
    // A done session leaves the list after 5 minutes.
    assert(ListedSessions(3000 + kListDoneMs).empty());

    HookEvent s2{"s2", "UserPromptSubmit", "", "/home/u/proj"};
    ApplyHookEvent(s2, 3000);
    assert(OverallState() == State::Working && g_sessions["s2"].name == L"proj");
    ExpireSessions(3000 + 31ULL * 60 * 1000);
    assert(g_sessions["s2"].state == State::Idle);
    assert(g_sessions["s1"].state == State::Done);
    HookEvent end{"s2", "SessionEnd", "", ""};
    ApplyHookEvent(end, 4000);
    assert(g_sessions.count("s2") == 0);

    Usage u;
    assert(ParseUsage(
        R"({"five_hour":{"utilization":42.0,"resets_at":"2026-12-09T16:30:00.5+00:00"},)"
        R"("seven_day":{"utilization":18,"resets_at":"2026-12-14T09:00:00Z"},"seven_day_opus":null})",
        u));
    assert(u.fiveHour == 42.0 && u.sevenDay == 18.0);
    assert(u.fiveHourReset == 1796833800LL);  // 2026-12-09 16:30:00 UTC
    Usage u2;
    assert(ParseUsage(R"({"five_hour":null,"seven_day":{"utilization":5}})", u2));
    assert(u2.fiveHour == -1 && u2.sevenDay == 5);
    assert(ParseIsoUtc("2026-12-09T18:30:00+02:00") == 1796833800LL);

    assert(FormatDuration(30) == L"<1m");
    assert(FormatDuration(14 * 60) == L"14m");
    assert(FormatDuration(2 * 3600 + 14 * 60 + 59) == L"2h 14m");
    assert(FormatDuration(3 * 86400 + 5 * 3600) == L"3d 5h");
    // Without LOCALAPPDATA the event folder path must be empty, never a bare
    // "\..." path that would point at the root of the current drive.
    SetEnvironmentVariableW(L"LOCALAPPDATA", nullptr);
    assert(EventDir().empty());
    RemoveEventDir(EventDir());  // Must do nothing.
    SetEnvironmentVariableW(L"LOCALAPPDATA", L"C:\\Users\\x\\AppData\\Local");
    assert(EventDir() ==
           L"C:\\Users\\x\\AppData\\Local\\windhawk-claude-code-usage");

    puts("selftest ok");
    return 0;
}
