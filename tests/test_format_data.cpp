// Run the patched Wipe_Encryption body with fake init and partition operations.
#include <cassert>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

#define TW_INCLUDE_CRYPTO

using Trace = std::vector<std::string>;
static Trace trace;
static std::string service_state;
static std::string error_message;
static bool stop_accepted;
static bool wait_succeeded;
static bool unmount_succeeded;
static bool mapper_removed;

namespace android::base {
std::string GetProperty(const std::string& key, const std::string& fallback) {
    assert(key == "init.svc.mobicore");
    return service_state.empty() ? fallback : service_state;
}

bool SetProperty(const std::string& key, const std::string& value) {
    assert(value == "mobicore");
    assert(key == "ctl.stop" || key == "ctl.start");
    trace.push_back(key);
    return key == "ctl.start" || stop_accepted;
}

bool WaitForProperty(const std::string& key, const std::string& expected,
                     std::chrono::milliseconds timeout) {
    assert(key == "init.svc.mobicore" && expected == "stopped");
    assert(timeout > std::chrono::milliseconds(0) && timeout <= std::chrono::seconds(5));
    trace.push_back("wait stopped");
    return wait_succeeded;
}

template <typename F>
struct ScopeGuard {
    F fn;
    ~ScopeGuard() { fn(); }
};
template <typename F>
ScopeGuard<F> make_scope_guard(F&& fn) {
    return {std::forward<F>(fn)};
}
}

struct BasePartition {
    bool PreWipeEncryption() { return true; }
    bool PostWipeEncryption() { return true; }
};
static BasePartition* make_partition() { return new BasePartition(); }
static int delete_crypto_blk_dev(char* device) {
    assert(std::string(device) == "userdata");
    trace.push_back("remove mapping");
    return mapper_removed ? 0 : -1;
}

namespace msg { enum Kind { kError, kWarning }; }
struct Msg {
    Msg(msg::Kind, const char*) {}
    const Msg& operator()(const std::string&) const { return *this; }
};
static void gui_msg(const Msg&) {}
static void gui_msg(const char*) {}
static void gui_err(const char* text) { error_message = text; }
#define LOGERR(text) gui_err(text)
#define LOGINFO(...) do {} while (0)

namespace TWFunc {
bool Block_Operations_Until_Reboot() { return false; }
void PostWipeEncryption() {}
}
enum { TW_IS_ENCRYPTED, FOX_DISABLE_FORCED_ENCRYPTION };
namespace DataManager {
void SetValue(int, int) {}
int GetIntValue(int) { return 0; }
}
static struct {
    void Add_MTP_Storage(unsigned int) {}
    bool Wipe_By_Path(const std::string&) { return true; }
} PartitionManager;

struct TWPartition {
    std::string Mount_Point = "/data", Decrypted_Block_Device = "/dev/block/dm-5";
    std::string Fstab_File_System = "f2fs", Display_Name = "Data", Key_Directory, Symlink_Mount_Point;
    bool Has_Data_Media = true, Is_Decrypted = true, Is_Encrypted = true;
    bool Is_Present = true, Is_FBE = true;
    unsigned int MTP_Storage_ID = 0;

    void Find_Actual_Block_Device() {}
    bool Mount(bool) { return true; }
    bool UnMount(bool) {
        trace.push_back("unmount");
        return unmount_succeeded;
    }
    bool Wipe(const std::string& filesystem) {
        assert(filesystem == "f2fs");
        assert(!Is_Decrypted && !Is_Encrypted && Decrypted_Block_Device.empty());
        trace.push_back("format");
        return true;
    }
    bool Wipe_Encryption();
};

#include "wipe_encryption.inc"

static void check(const std::string& state, bool success, const Trace& expected,
                  const char* error_key = "", bool accept_stop = true, bool wait = true,
                  bool remove_mapper = true, const char* mount = "/data", bool mapped = true) {
    service_state = state;
    trace.clear();
    error_message.clear();
    stop_accepted = accept_stop;
    wait_succeeded = wait;
    unmount_succeeded = true;
    mapper_removed = remove_mapper;
    TWPartition data;
    data.Mount_Point = mount;
    if (!mapped) {
        data.Is_Decrypted = false;
        data.Is_Encrypted = false;
        data.Decrypted_Block_Device.clear();
    }
    assert(data.Wipe_Encryption() == success);
    assert(trace == expected);
    if (success) {
        assert(!data.Is_Decrypted && !data.Is_Encrypted && data.Decrypted_Block_Device.empty());
        assert(error_message.empty());
    } else {
        assert(data.Is_Decrypted && data.Is_Encrypted && data.Decrypted_Block_Device == "/dev/block/dm-5");
        assert(error_message.rfind(error_key, 0) == 0);
    }
}

int main() {
    const Trace format_order = {"unmount", "remove mapping", "format"};
    check("running", true, {"ctl.stop", "wait stopped", "unmount", "remove mapping", "format", "ctl.start"});
    check("stopped", true, format_order);
    check("", true, format_order);
    check("stopping", true, {"wait stopped", "unmount", "remove mapping", "format"});
    check("running", false, {"ctl.stop"}, "spaced_format_mobicore_stop_failed=", false);
    check("running", false, {"ctl.stop", "wait stopped", "ctl.start"},
          "spaced_format_mobicore_stop_failed=", true, false);
    check("running", false, {"ctl.stop", "wait stopped", "unmount", "remove mapping", "ctl.start"},
          "spaced_format_crypto_busy=", true, true, false);
    check("running", true, {"unmount", "format"}, "", true, true, true, "/cache", false);
}
