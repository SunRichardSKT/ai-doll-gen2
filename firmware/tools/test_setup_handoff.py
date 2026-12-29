"""Exercise S3 pairing timers and configuration access with a simulated station."""
from pathlib import Path
import subprocess
import tempfile


SRC = Path(__file__).resolve().parents[1] / "src"


def between(source, start, stop):
    i = source.index(start)
    return source[i:source.index(stop, i)]


def run():
    network = (SRC / "network_state.h").read_text(encoding="utf8")
    main = (SRC / "main.cpp").read_text(encoding="utf8")
    # Compile the actual AP control and expiry paths. No radio, NVS or GPIO access.
    code = r"""
#include <cassert>
#include <string>
#include "network_policy.h"
#include "event_clock.h"
struct String : std::string {
    using std::string::string;
    bool isEmpty() const { return empty(); }
};
struct Preferences {
    bool writable = true;
    bool putBool(const char*, bool) { return writable; }
} prefs;
static uint32_t now, apLastAttempt, connectAt, ledOverrideUntil;
static uint32_t millis(){return now;}
static bool connectPending = false;
static const String ssid="fixture";
static constexpr int WL_CONNECTED=1;
struct Station { int status(){return WL_CONNECTED;} } WiFi;
"""
    code += between(network, "enum class NetworkMode", "static String apStartError")
    code += between(network, "static void scheduleConfigAPClose", "static void closeConfigAP")
    code += r"""
static void closeConfigAP(){setupWindow.close(); closeSetupAt=0; configAP=false;}
static void startConfigAP(){configAP=true; apLastAttempt=millis();}
"""
    code += between(network, "static bool setSetupHotspotAlwaysOn", "static void beginNetworkConnect")
    code += between(network, "static void networkTick(", " bool held=") + "}\n"
    code += r"""
int main(){
    // Timeout crosses millis() rollover. During OTA no new pairing window opens.
    now=UINT32_MAX-1000;
    openConfigAP(NetworkMode::SETUP);
    scheduleConfigAPClose("handoff-a");
    now+=299; networkTick(); assert(configAP);
    now+=1; networkTick(); assert(!configAP);
    assert(!confirmSetupHandoff("different"));
    now+=29999; networkTick(); assert(!configAP);
    now+=1; networkTick(false); assert(!configAP);
    networkTick(true); assert(configAP && setupWindow.remaining(now)==600000);
    assert(!confirmSetupHandoff("handoff-a"));
    now+=600000; networkTick(); assert(!configAP);

    // Confirmation binds to the active handoff only, and is single-use.
    openConfigAP(NetworkMode::SETUP);
    scheduleConfigAPClose("handoff-b");
    now+=300; networkTick();
    assert(!confirmSetupHandoff("handoff-a"));
    assert(confirmSetupHandoff("handoff-b"));
    assert(!confirmSetupHandoff("handoff-b"));
    now+=30000; networkTick(); assert(!configAP);

    // A persistent radio still requires pairing once the temporary window ends.
    openConfigAP(NetworkMode::SETUP);
    prefs.writable=false;
    assert(!setSetupHotspotAlwaysOn(true) && !setupHotspotAlwaysOn);
    prefs.writable=true;
    assert(setSetupHotspotAlwaysOn(true));
    assert(configurationAccessAllowed(setupWindow.remaining(now),true,false,false,false));
    assert(!configurationAccessAllowed(setupWindow.remaining(now),false,false,false,false));
    now+=600000; networkTick();
    assert(configAP && !configurationAccessAllowed(setupWindow.remaining(now),true,false,false,false));
    assert(configurationAccessAllowed(false,false,true,false,false));
    assert(!configurationAccessAllowed(false,false,true,true,false));
    assert(setSetupHotspotAlwaysOn(false));
    now+=300; networkTick(); assert(!configAP);

    EventClock clock;
    const uint64_t utc=1797931310000ULL;
    assert(!clock.synced() && clock.at(0)==0);
    clock.observe(1000,utc);
    const uint64_t start=clock.at(2000);
    clock.observe(2010,utc-1000);
    assert(clock.at(2020)>start);
}
"""
    confirm = between(main, 'web.on("/api/pairing/confirm",HTTP_POST', 'web.on("/api/security"')
    for condition in ("!networkReady()", "web.client().localIP()!=WiFi.localIP()",
                      "!originOK()", 'web.header("X-Setup-Token")!=token', 'web.send(403,'):
        assert condition in confirm.split("confirmSetupHandoff(", 1)[0]
    assert 'networkTick(!otaActive&&!otaCommitted)' in main
    with tempfile.TemporaryDirectory() as tmp:
        binary = Path(tmp) / "handoff.exe"
        subprocess.run(["g++", "-std=c++11", "-I", str(SRC), "-x", "c++", "-", "-o", str(binary)],
                       input=code, text=True, check=True)
        subprocess.run([str(binary)], check=True)
    print("PASS: pairing expiry, rollover, OTA, single confirmation, persistent hotspot access and event clock")


if __name__ == "__main__":
    run()
