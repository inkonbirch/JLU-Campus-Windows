#include "Policy.hpp"
#include <cassert>
#include <cstdio>
int main() {
    Str key = networkKey(L"NIC", 0xc0000203, 24, 1);
    assert(!key.empty() && key == networkKey(L"NIC", 0xc0000204, 24, 1));
    assert(key != networkKey(L"other", 0xc0000203, 24, 1));
    assert(key != networkKey(L"NIC", 0xc0000203, 24, 2));
    assert(key != networkKey(L"NIC", 0xc0000303, 24, 1));
    assert(networkKey(L"NIC", 1, 0, 0).empty());
    Recovery r;
    r.begin(key);
    for (int i = 0; i < 60; i++)
        assert(r.tick(L"other") == Recovery::Wait);
    assert(r.tick(key) == Recovery::Expired);
    r.begin(key);
    for (int i = 1; i <= 3; i++) {
        assert(r.tick(key) == Recovery::Connect);
        assert(!r.retry(OFF_WRONG_PASS));
        assert(r.retry(OFF_TIMEOUT) == (i < 3));
    }
    assert(r.tick(key) == Recovery::Expired);
    r.clear();
    assert(!r.retry(OFF_TIMEOUT) && r.tick(key) == Recovery::Expired);
    assert(!shouldKeep(true, true, true, false) && shouldKeep(true, true, true, true) &&
           !shouldKeep(false, true, false, true));
    assert(validInput(L"campus", 36) && !validInput(L"", 16) && !validInput(L"hello\n", 16));
    puts("PASS: adapter, network, gateway, sleep, retries, cancellation, power and input checks");
}
