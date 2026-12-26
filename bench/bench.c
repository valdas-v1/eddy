// Posts the same simulated input for any app that handles the mouse, and prints the CPU time that app
// spent on it, as counted by macOS (proc_pid_rusage).
//
//   clang -O2 bench.c -o bench -framework ApplicationServices -framework IOKit \
//       -F/System/Library/PrivateFrameworks -framework SkyLight
//   ./bench PID LABEL TRACKPAD_ID MOUSE_ID
//
// The two IDs are decimal registry entry IDs of a real trackpad and mouse (`hidutil list` shows them in
// hex), because some apps treat devices differently. Run one app at a time and leave the Mac alone for
// the minute it takes. The terminal needs permission under Privacy & Security > Accessibility.
#include <ApplicationServices/ApplicationServices.h>
#include <libproc.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

// Private, but the only way to say which device an event came from.
typedef const void *HIDEvent;
extern HIDEvent IOHIDEventCreate(CFAllocatorRef, uint32_t type, uint64_t time, uint32_t options);
extern void IOHIDEventSetSenderID(HIDEvent, uint64_t);
extern void IOHIDEventSetFloatValue(HIDEvent, uint32_t field, double);
extern void SLEventSetIOHIDEvent(CGEventRef, HIDEvent);

enum { MOVES, TRACKPAD, WHEEL, IDLE, KEYS };

// Marks our own events. The second value marks every other one, which goes the other way.
#define TAG 7777

static uint64_t trackpad_id, mouse_id;
static int ours[64], others[64];
static long reversed, kept;
static double ns_per_tick;

static double now(void) {
    return mach_absolute_time() * ns_per_tick;
}

static void set_device(CGEventRef event, int kind, double value) {
    HIDEvent hid = IOHIDEventCreate(0, kind == MOVES ? 17 : 6, mach_absolute_time(), 0);
    IOHIDEventSetSenderID(hid, kind == TRACKPAD ? trackpad_id : mouse_id);
    IOHIDEventSetFloatValue(hid, kind == MOVES ? 0x110000 : 0x60001, value);
    SLEventSetIOHIDEvent(event, hid);
    CFRelease(hid);
}

// Sees every event after the app did, and counts which scrolls it reversed.
static CGEventRef on_event(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *context) {
    if (type > 63)
        return event;
    long tag = CGEventGetIntegerValueField(event, kCGEventSourceUserData);
    if (tag >= TAG && tag <= TAG + 1) {
        ours[type]++;
        if (type == kCGEventScrollWheel) {
            int smooth = CGEventGetIntegerValueField(event, kCGScrollWheelEventIsContinuous) != 0;
            long delta = CGEventGetIntegerValueField(event, smooth ? kCGScrollWheelEventPointDeltaAxis1
                                                                   : kCGScrollWheelEventDeltaAxis1);
            long sent = tag == TAG ? 1 : -1;
            if (delta == sent)
                kept++;
            else if (delta == -sent)
                reversed++;
        }
    } else
        others[type]++;
    return event;
}

static struct rusage_info_v4 usage(int pid) {
    struct rusage_info_v4 u;
    if (proc_pid_rusage(pid, RUSAGE_INFO_V4, (rusage_info_t *)&u)) {
        puts("no such process");
        exit(1);
    }
    return u;
}

static void wait_for(double seconds) {
    CFRunLoopRunInMode(kCFRunLoopDefaultMode, seconds, 0);
}

static CGEventRef new_event(int kind, int odd) {
    if (kind == MOVES) {
        CGEventRef current = CGEventCreate(0);
        CGPoint pointer = CGEventGetLocation(current);
        CFRelease(current);
        CGEventRef event = CGEventCreateMouseEvent(0, kCGEventMouseMoved, pointer, 0);
        CGEventSetDoubleValueField(event, kCGMouseEventDeltaX, odd ? 1 : -1);
        return event;
    }
    if (kind == KEYS)
        return CGEventCreateKeyboardEvent(0, 90, false); // letting go of F20
    return CGEventCreateScrollWheelEvent(0, kind == TRACKPAD ? 0 : 1, 1, odd ? -1 : 1);
}

// Sends `count` events, 250 a second. IDLE waits `count` seconds instead.
static void phase(int pid, const char *label, const char *name, int kind, int count) {
    memset(ours, 0, sizeof ours);
    memset(others, 0, sizeof others);
    reversed = kept = 0;
    wait_for(0.5);
    struct rusage_info_v4 before = usage(pid);
    double start = now();
    if (kind == IDLE)
        wait_for(count);
    else
        for (int i = 0; i < count; i++) {
            int odd = i & 1;
            CGEventRef event = new_event(kind, odd);
            if (kind != KEYS)
                set_device(event, kind, odd ? -1 : 1);
            CGEventSetIntegerValueField(event, kCGEventSourceUserData, TAG + odd);
            CGEventPost(kCGHIDEventTap, event);
            CFRelease(event);
            double due = start + (i + 1) * 4e6;
            while (now() < due)
                wait_for((due - now()) / 1e9);
        }
    wait_for(0.5);
    struct rusage_info_v4 after = usage(pid);
    double seconds = (now() - start) / 1e9;
    double cpu = ((after.ri_user_time + after.ri_system_time) -
                  (before.ri_user_time + before.ri_system_time)) * ns_per_tick / 1e3;
    int seen = ours[kCGEventMouseMoved] + ours[kCGEventScrollWheel] + ours[kCGEventKeyUp];
    // Anything here means somebody used the Mac meanwhile, so run it again.
    int disturbed = 0;
    for (int i = 0; i < 64; i++)
        disturbed += others[i];
    printf("%-12s %-9s sent=%d seen=%d disturbed=%d", label, name, kind == IDLE ? 0 : count, seen, disturbed);
    if (kind == IDLE)
        printf(" %.0f us/s", cpu / seconds);
    else
        printf(" %.1f us/event", cpu / count);
    if (kind == TRACKPAD || kind == WHEEL)
        printf(" reversed=%ld kept=%ld", reversed, kept);
    printf(" memory=%.1f MB\n", after.ri_phys_footprint / 1048576.0);
    fflush(stdout);
}

int main(int argc, char **argv) {
    if (argc != 5) {
        fputs("usage: bench PID LABEL TRACKPAD_ID MOUSE_ID\n", stderr);
        return 2;
    }
    mach_timebase_info_data_t base;
    mach_timebase_info(&base);
    ns_per_tick = (double)base.numer / base.denom;
    int pid = atoi(argv[1]);
    trackpad_id = strtoull(argv[3], 0, 10);
    mouse_id = strtoull(argv[4], 0, 10);
    CGEventMask mask = CGEventMaskBit(kCGEventMouseMoved) | CGEventMaskBit(kCGEventLeftMouseDragged) |
                       CGEventMaskBit(kCGEventRightMouseDragged) | CGEventMaskBit(kCGEventScrollWheel) |
                       CGEventMaskBit(kCGEventOtherMouseDragged) | CGEventMaskBit(kCGEventKeyDown) |
                       CGEventMaskBit(kCGEventKeyUp) | CGEventMaskBit(kCGEventLeftMouseDown);
    CFMachPortRef tap = CGEventTapCreate(kCGSessionEventTap, kCGTailAppendEventTap,
                                         kCGEventTapOptionListenOnly, mask, on_event, 0);
    if (!tap) {
        puts("macOS refused the event tap");
        return 1;
    }
    CFRunLoopAddSource(CFRunLoopGetCurrent(), CFMachPortCreateRunLoopSource(0, tap, 0), kCFRunLoopCommonModes);
    phase(pid, argv[2], "moves", MOVES, 1500);
    phase(pid, argv[2], "trackpad", TRACKPAD, 1500);
    phase(pid, argv[2], "wheel", WHEEL, 750);
    phase(pid, argv[2], "keys", KEYS, 750);
    phase(pid, argv[2], "idle", IDLE, 30);
}
