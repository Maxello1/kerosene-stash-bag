#define VICEHOOK_BUILDING
#include "stash_bag.cpp"

#include <cassert>
#include <vector>

namespace {

constexpr int kInventory = -1073741821;
// Kerosene 0.13.5 data/items.txt. These are fixtures, not a runtime whitelist.
constexpr uint32_t kMarkedBills[] = {0x0E75D177, 0x20B875FC, 0x38AA25DF, 0x4D394EFD, 0xFAEF2A6A};
constexpr uint32_t kJewelry[] = {0x961EDE90, 0xC7E59BAC, 0xF0C21B48, 0x8F07F1C7};
constexpr uint32_t kCocaine = 0xE60D02F5;
constexpr uint32_t kWeed = 0xBEFB879F;
constexpr uint32_t kDrugs[] = {kCocaine, kWeed, 0xC4068DE5, 0xD298FD10, 0x8F9D8CFA, 0x1447376B, 0xAFE9DBAA,
                               0xB86E6A13, 0xB09043FB, 0x446B2FFD, 0xED5FEE9F, 0xF7E34C21, 0x2344AD8C, 0x849EFA14};
constexpr std::array<int32_t, 5> kAmounts{1, 10, 50, 100, 1000};

Guid id(uint32_t value) { return {{0, 0x80000000, value, 0x100}}; }

struct Loot {
    uint32_t type;
    int64_t quantity;
    uint32_t slot{kLootSlot};
    uint32_t children{};
    bool expired{};
};

struct Fixture {
    uint32_t version{kGameBuild};
    uint32_t character{kJason};
    uint32_t carried{1};
    std::vector<Loot> loot{{kJewelry[0], 22}};
    bool wrongLootParent{};
    int waits{};
    uint32_t requestedCharacterSlot{};
    uint64_t native{};
    uint64_t args[5]{};
    size_t cells{};
    uint64_t ret[2]{};
} g_fixture;

std::array<int32_t, 5> g_registeredAmounts{};
size_t g_registeredCount = 0;

template <typename T>
T& ref(size_t cell) {
    return *reinterpret_cast<T*>(g_fixture.args[cell]);
}

void setItem(Item& item, Guid guid, uint32_t type, Guid parent, uint32_t slot, int64_t quantity, uint32_t children) {
    item.guid = guid;
    item.type = type;
    item.parent = parent;
    item.slot = slot;
    item.quantity = quantity;
    item.children = children;
}

KeroItem registerAction(void*, KeroMenu, const char* label, const char*, KeroActionFn action, void* user) {
    if (action == onInspect) return 1;

    assert(action == onAdd && user && g_registeredCount < g_registeredAmounts.size());
    const auto& option = *static_cast<const AddOption*>(user);
    char expected[32];
    std::snprintf(expected, sizeof expected, "Add %d Loot", option.quantity);
    assert(std::strcmp(label, expected) == 0);
    g_registeredAmounts[g_registeredCount++] = option.quantity;
    return static_cast<KeroItem>(g_registeredCount) + 1;
}

}  // namespace

VH_API uint32_t getGameVersion() { return g_fixture.version; }
VH_API void* getGameBase() { return nullptr; }
VH_API void scriptWait(DWORD ms) { assert(ms == 0); ++g_fixture.waits; }
VH_API BOOL nativeExists(uint64_t) { return TRUE; }
VH_API void nativeInit(uint64_t native) {
    g_fixture.native = native;
    g_fixture.cells = 0;
    g_fixture.ret[0] = g_fixture.ret[1] = 0;
}

VH_API void nativePush64(uint64_t cell) {
    assert(g_fixture.cells < 5);
    g_fixture.args[g_fixture.cells++] = cell;
}

VH_API uint64_t* nativeCall() {
    auto& fixture = g_fixture;
    const uint32_t lead = fixture.character == kJason ? 10 : 20;
    switch (fixture.native) {
        case kPlayerPed: fixture.ret[1] = 1; break;
        case kPersistentCharacterFromPed:
            assert(fixture.cells == 2 && fixture.args[1] == 1);
            fixture.ret[1] = 2;
            break;
        case kCharacterHash:
            assert(fixture.cells == 2 && fixture.args[1] == 2);
            fixture.ret[0] = fixture.character;
            break;
        case kInventoryFromPed: fixture.ret[0] = static_cast<uint32_t>(kInventory); break;
        case kGuidFromItem:
            assert(static_cast<int32_t>(fixture.args[0]) == kInventory);
            if (fixture.args[2] == kCharacterItem) {
                assert(!ref<Guid>(1).valid());
                fixture.requestedCharacterSlot = static_cast<uint32_t>(fixture.args[3]);
                ref<Guid>(4) = id(lead);
            } else {
                assert(fixture.args[2] == kCarriedBags && fixture.args[3] == kCarriedBagsSlot);
                assert(ref<Guid>(1) == id(lead));
                ref<Guid>(4) = id(lead + 1);
            }
            fixture.ret[0] = 1;
            break;
        case kGetItem:
            assert(ref<Guid>(1) == id(lead + 1));
            setItem(ref<Item>(2), id(lead + 1), kCarriedBags, id(lead), kCarriedBagsSlot, 1, fixture.carried);
            fixture.ret[0] = 1;
            break;
        case kGetChild:
            if (ref<Guid>(1) == id(lead + 1)) {
                assert(fixture.args[2] == 0);
                setItem(ref<Item>(3), id(lead + 2), 0x970D49AE, id(lead + 1), kBagSlot, 1,
                        static_cast<uint32_t>(fixture.loot.size()));
            } else {
                assert(ref<Guid>(1) == id(lead + 2));
                const auto index = static_cast<uint32_t>(fixture.args[2]);
                const auto& loot = fixture.loot.at(index);
                const Guid parent = fixture.wrongLootParent ? id(900) : id(lead + 2);
                setItem(ref<Item>(3), id(lead + 3 + index), loot.type, parent, loot.slot, loot.quantity, loot.children);
                ref<Item>(3).expired = loot.expired;
            }
            fixture.ret[0] = 1;
            break;
        default: assert(false);
    }
    return fixture.ret;
}

void checkSingleType(uint32_t type) {
    g_fixture.loot = {{type, 22}};
    Bag before{};
    assert(readBag(before) == nullptr && before.targetItem() == type);
    assert(before.quantities.at(type) == 22);
    onInspect(nullptr);
    assert(!g_pending && std::strcmp(g_status, "Equipped bag: 22 units of loot") == 0);
    assert(countAdded(before, before, type, 1) == 0);
    for (const int32_t amount : kAmounts) {
        assert(submitLoot(before, type, amount) == SubmitResult::Unavailable); // no game in the test
        g_fixture.loot = {{type, 22 + amount}};
        Bag after{};
        assert(readBag(after) == nullptr);
        assert(countAdded(before, after, type, amount) == amount);
        assert(countAdded(before, after, type, amount - 1) == -1);
        g_fixture.waits = 0;
        verifyAddition(before, type, amount);
        assert(g_fixture.waits == 1 && !g_writesStopped);
    }
}

void checkMixedBag() {
    g_fixture.loot = {{kJewelry[1], 3}, {kMarkedBills[0], 8}, {kWeed, 4}, {kMarkedBills[0], 5}};
    Bag before{};
    assert(readBag(before) == nullptr && before.quantities.size() == 3);
    assert(before.quantities.at(kMarkedBills[0]) == 13 && before.targetItem() == kMarkedBills[0]);
    inspect(nullptr);
    assert(std::strcmp(g_status, "Equipped bag: 20 units of loot") == 0);

    // Same bag, children reordered, bills merged and another item split.
    g_fixture.loot = {{kWeed, 2}, {kMarkedBills[0], 23}, {kJewelry[1], 3}, {kWeed, 2}};
    Bag after{};
    assert(readBag(after) == nullptr);
    const uint32_t type = before.targetItem();
    assert(countAdded(before, after, type, 10) == 10);
    assert(countAdded(before, after, type, 1000) == 10);
    assert(countAdded(before, after, type, 1) == -1);
    g_fixture.waits = 0;
    verifyAddition(before, type, 10);
    assert(g_fixture.waits == 1 && !g_writesStopped);
    assert(std::strcmp(g_status, "Added 10 units of loot to your equipped bag") == 0);
    after.quantities[kWeed]++;
    assert(countAdded(before, after, type, 10) == -1);
    after.quantities.erase(kWeed);
    assert(countAdded(before, after, type, 10) == -1);
    after.quantities[kCocaine] = 4;
    assert(countAdded(before, after, type, 10) == -1);
    after = before;
    --after.quantities[type];
    assert(countAdded(before, after, type, 10) == -1);
    after = before;
    ++after.inventory;
    assert(countAdded(before, after, type, 10) == -1);
    after = before;
    after.guid = id(123);
    assert(countAdded(before, after, type, 10) == -1);
}

int main() {
    Bag jason{};
    assert(readBag(jason) == nullptr && jason.guid == id(12));
    assert(g_fixture.requestedCharacterSlot == kJasonSlot && jason.quantities.at(kJewelry[0]) == 22);
    assert(submitLoot(jason, kCocaine, 1) == SubmitResult::Refused);
    assert(submitLoot(jason, kJewelry[0], 0) == SubmitResult::Refused);
    assert(submitLoot(jason, kJewelry[0], kMaxAddition + 1) == SubmitResult::Refused);

    g_fixture.character = kLucia;
    Bag lucia{};
    assert(readBag(lucia) == nullptr && lucia.guid == id(22));
    assert(g_fixture.requestedCharacterSlot == kLuciaSlot && lucia.quantities.at(kJewelry[0]) == 22);

    Bag rejected{};
    g_fixture.carried = 0;
    assert(std::strcmp(readBag(rejected), "No equipped stash bag found") == 0);
    g_fixture.carried = 2;
    assert(std::strcmp(readBag(rejected), "Carry exactly one bag to use this addon") == 0);
    g_fixture.carried = 1;
    g_fixture.wrongLootParent = true;
    assert(std::strcmp(readBag(rejected), "Unexpected stash bag contents") == 0);
    g_fixture.wrongLootParent = false;
    for (const auto& bad : {Loot{0, 5}, Loot{UINT32_MAX, 5}, Loot{kWeed, 0}, Loot{kWeed, -1},
                            Loot{kWeed, 1'000'001}, Loot{kWeed, 1, kBagSlot}, Loot{kWeed, 1, kLootSlot, 1},
                            Loot{kWeed, 1, kLootSlot, 0, true}}) {
        g_fixture.loot = {{kJewelry[0], 2}, bad};
        assert(std::strcmp(readBag(rejected), "Unexpected stash bag contents") == 0);
    }
    g_fixture.loot.assign(65, {kCocaine, 5});
    assert(std::strcmp(readBag(rejected), "Unexpected stash bag layout") == 0);
    g_fixture.version = 0;
    assert(std::strcmp(readBag(rejected), "Needs Xbox game build 1.0.2.1") == 0);
    g_fixture.version = kGameBuild;

    KeroseneAddonInfoV1 info{};
    info.size = sizeof info;
    assert(kerosene_addon_info(&info) == KEROSENE_OK);
    assert(info.abi_major == 1 && info.abi_minor == 1);
    assert(std::strcmp(info.id, "stash-bag") == 0 && std::strcmp(info.name, "Stash Bag") == 0);
#ifdef KEROSENE_ADDON_MANIFEST
    const auto& manifest = kerosene_addon_manifest;
    assert(manifest.magic == KEROSENE_MANIFEST_MAGIC && manifest.size == sizeof manifest);
    assert(manifest.abi_major == info.abi_major && manifest.abi_minor == info.abi_minor);
    assert(std::strcmp(manifest.id, info.id) == 0 && std::strcmp(manifest.name, info.name) == 0);
    assert(std::strcmp(manifest.version, info.version) == 0);
#endif

    KeroseneApiV1 api{};
    api.size = sizeof api;
    api.abi_major = KEROSENE_ADDON_ABI_MAJOR;
    api.abi_minor = KEROSENE_ADDON_ABI_MINOR;
    api.log = [](void*, int32_t, const char*) {};
    api.notify = [](void*, const char*) {};
    api.post_job = [](void*, const char*, KeroJobFn job, void* user) -> int32_t {
        job(user);
        return KEROSENE_OK;
    };
    api.menu_create = [](void*, const char*) -> KeroMenu { return 1; };
    api.add_action = registerAction;
    api.add_info = [](void*, KeroMenu, const char*, const char*, KeroTextFn, void*) -> KeroItem { return 1; };
    api.item_set_badge = [](void*, KeroItem, int32_t badge) -> int32_t {
        assert(badge == KEROSENE_BADGE_EXP);
        return KEROSENE_OK;
    };
    auto shorter = api;
    shorter.size = offsetof(KeroseneApiV1, log);
    assert(kerosene_addon_init(&shorter) == KEROSENE_UNSUPPORTED_ABI);
    auto incompatible = api;
    incompatible.abi_major++;
    assert(kerosene_addon_init(&incompatible) == KEROSENE_UNSUPPORTED_ABI);
    assert(kerosene_addon_init(&api) == KEROSENE_OK);
    assert(g_registeredAmounts == kAmounts);
    for (uint32_t character : {kJason, kLucia}) {
        g_fixture.character = character;
        for (auto type : kMarkedBills) checkSingleType(type);
        for (auto type : kJewelry) checkSingleType(type);
        for (auto type : kDrugs) checkSingleType(type);
    }
    checkMixedBag();
    g_fixture.loot.clear();
    onAdd(&g_addOptions[0]);
    assert(!g_pending && !g_writesStopped && std::strcmp(g_status, "Collect loot in this bag first") == 0);
    std::printf("Stash Bag %s inventory and API %u.%u checks passed.\n", info.version, api.abi_major, api.abi_minor);
}
