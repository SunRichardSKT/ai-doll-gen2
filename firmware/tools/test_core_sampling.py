"""Run the Gen2 sampling loop with deterministic clock and sensor inputs on a host."""

from pathlib import Path
import subprocess
import tempfile


TESTS = Path(__file__).resolve().parent
ROOT = TESTS.parent
SOURCE = ROOT / "src"


def section(source, start, stop):
    return source[source.index(start):source.index(stop, source.index(start))]


touch = (SOURCE / "touch_events.h").read_text(encoding="utf-8")
board = (SOURCE / "gen2_board.h").read_text(encoding="utf-8")
driver = (SOURCE / "gen2_board.cpp").read_text(encoding="utf-8")
program = r"""
#include <cassert>
#include <cstring>
#include "pose_tracker.h"
#include <string>
#include <vector>
#include "imu_readings.h"
#include "pressure_calibration.h"
using String = std::string;
using std::max;
constexpr int MAX_CHANNELS=8;
enum class DeviceKind {PRESSURE};
struct Channel { String name; DeviceKind kind=DeviceKind::PRESSURE; int driver=0,mux=0,on=1200,off=800; bool present=false; };
Channel channels[MAX_CHANNELS];
struct Reading { String source,fault; bool sampled=false,valid=false; int value=0,raw=0,mv=-1; uint64_t at=0; };
Reading readings[MAX_CHANNELS];
bool sensorEnabled=true;
uint64_t ticks=0;
uint64_t touchNow(){return ticks;}
uint64_t deviceWallTime(){return 0;}
bool physicalChannel(const Channel& c){return c.present;}
const char* driverName(int){return "mux_adc";}
"""
program += section(touch, "static uint32_t touchSeq", "static uint64_t touchNow")
program += """
std::vector<TouchRecord> records;
void persistTouchRecord(const TouchRecord& r){records.push_back(r);}
namespace Gen2 {
"""
program += section(board, "struct PressureSample", "void begin")
program += """
PressureSample samples[8];
void tick(uint8_t mask){assert(mask == 0xff); }
const PressureSample& pressure(uint8_t slot){return samples[slot];}
}
"""
program += section(touch, "static TouchRecord &newRecord", "// Compatibility status")
program += section(touch, "static void touchTick()", "static void touchRead(")
program += r"""
void sample(int slot,int raw,int mv,const char* error=nullptr){
    Gen2::samples[slot]={uint32_t(++ticks),raw,mv,error};
    touchTick();
}
int main(){
    Gen2::ImuReadings imu;
    bmi2_sens_data data{};
    data.acc.z=8192;
    data.status=BMI2_DRDY_ACC_MASK;
    uint32_t start=0xfffffff0U;
    imu.update(data,start);
    assert(!imu.valid(start));
    data.status=BMI2_DRDY_GYR_MASK;
    data.acc.z=0;
    imu.update(data,start+20);
    assert(imu.valid(start+20) && imu.inclination()==0);
    data.status=0;
    imu.update(data,start+201);
    assert(!imu.valid(start+201));
    data.status=BMI2_DRDY_ACC_MASK|BMI2_DRDY_GYR_MASK;
    data.acc.x=8192;
    imu.update(data,500);
    assert(fabs(imu.inclination()-90)<0.01);
    data.acc.x=0;data.acc.z=-8192;imu.update(data,520);
    assert(fabs(imu.inclination()-180)<0.01);
    data.acc.z=0;imu.update(data,540);
    assert(isnan(imu.inclination()));
    Gen2::PoseTracker pose;
    data.acc.z=8192;
    start=0xffffff00U;
    const auto feed=[&](uint32_t t){imu.update(data,t);pose.update(imu,t);};
    for(unsigned i=0;i<30;i++) feed(start+i*20);
    assert(!pose.stable(start+580));
    feed(start+600);
    assert(pose.stable(start+600) && !strcmp(pose.orientation(),"+Z"));
    const auto reference=pose.gravity();
    assert(reference.plausible() && !pose.stable(start+820));
    data.acc.z=0;data.acc.y=-8192;
    for(unsigned i=0;i<=30;i++) feed(1000+i*20);
    assert(pose.stable(1600) && !strcmp(pose.orientation(),"-Y"));
    assert(fabs(reference.angleTo(pose.gravity())-90)<0.01);
    data.gyr.x=1200;feed(1620);assert(!pose.stable(1620));
    data.gyr.x=0;data.acc.y=0;feed(1640);assert(!pose.stable(1640));

    for(int i=0;i<8;i++){
        channels[i].present=true;
        channels[i].mux=i;
        channels[i].name="point-"+std::to_string(i);
    }
    for(int i=0;i<8;i++){
        for(int n=0;n<3;n++)sample(i,1800+i*24,1800-i*20);
        assert(records.back().channel==i && records.back().body==channels[i].name);
        assert(records.back().phase=="start" && records.back().source=="sensor");
        const auto id=records.back().touch;
        for(int n=0;n<3;n++)sample(i,500,2897);
        assert(records.back().channel==i && records.back().touch==id && records.back().phase=="end");
    }
    assert(records.size()==16);
    records.clear();
    channels[0].name="left";channels[1].name="right";
    for(int i=0;i<3;i++){sample(0,2000,1688);sample(1,2200,1527);}
    assert(records.size()==2 && records[0].mv==1688 && records[0].phase=="start");
    sample(0,0,-1,"ads1115_read_failed");
    assert(records.size()==3 && records[2].phase=="end" && records[2].touch==records[0].touch);
    assert(!records[2].valid && records[2].body=="left" && records[2].source=="sensor");
    assert(records[2].quality=="ads1115_read_failed" && records[2].peak==2000);
    assert(!readings[0].valid && readings[0].mv==-1 && touches[1].active);
    sample(0,0,-1,"ads1115_start_failed");
    assert(records.size()==3);
    for(int i=0;i<3;i++)sample(1,500,2897);
    assert(records.size()==4 && records.back().valid && records.back().mv==2897);
    assert(records.back().touch==records[1].touch && readings[1].value==500);
    for(int i=0;i<3;i++)sample(0,1900,1769);
    assert(records.size()==5 && records.back().touch!=records[0].touch);

    calibration.engaged=calibration.capturing=true;calibration.stage=1;calibration.channel=1;
    calibration.deadline=1000;calibration.expires=5000;
    sample(1,1700,1930);
    assert(calibration.stages[1].count==1);
    sample(1,0,-1,"ads1115_read_failed");
    assert(!calibration.capturing && calibration.stages[1].count==0 && touches[0].active);

    // The sensor can drop after all stages finish, while waiting for the user to save.
    calibration.stage=2;
    calibration.error.clear();
    for(int n=0;n<20;n++){
        calibration.stages[0].add(300);
        calibration.stages[1].add(1500);
        calibration.stages[2].add(2600);
    }
    assert(pressureThresholds(calibration.stages).valid);
    sample(1,0,-1,"ads1115_start_failed");
    assert(calibration.stages[2].count==0 && !pressureThresholds(calibration.stages).valid);
    assert(calibration.stages[0].count==20 && calibration.stages[1].count==20);
}
"""


def run_cpp(directory, source, name):
    test = directory / (name + ".cpp")
    executable = directory / (name + ".exe")
    test.write_text(source, encoding="utf-8")
    subprocess.run(["g++", "-std=c++11", "-I", str(SOURCE), "-I", str(ROOT / "lib/BoschBMI270"),
                    str(test), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True)


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)
        run_cpp(path, program, "sampling")
        bus = (TESTS / "test_pressure_bus.cpp").read_text(encoding="utf-8")
        bus_driver = section(board, "struct PressureSample", "void begin")
        bus_driver += section(driver, "constexpr int HubResetA", "constexpr int PowerFault")
        bus_driver += section(driver, "constexpr uint16_t AdsSingleShot", "TwoWire imuBus")
        bus_driver += section(driver, "PressureRoute routes", "#ifdef GEN2_REVE")
        bus_driver += section(driver, "void inspect(uint8_t mask)", "bool savePoseReference")
        model = bus.replace('#include "pressure_driver.inc"', bus_driver)
        run_cpp(path, model, "pressure_bus")
        run_cpp(path, "#define GEN2_HEARTBEAT_BENCH\n" + model, "heartbeat_bus")
        run_cpp(path, (TESTS / "test_reve_expander.cpp").read_text(encoding="utf-8"), "expander")
    print("PASS: BMI270 inclination and pose; U17; timed inspection; direct and multiplexed ADS1115; "
          "event attribution, release, branch isolation, recovery and calibration; "
          "local DRV2605L bench sequences, shared bus and fault stops")
