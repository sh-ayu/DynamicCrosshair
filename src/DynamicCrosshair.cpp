#include <ll/api/memory/Hook.h>
#include <ll/api/mod/RegisterHelper.h>
#include <mc/client/game/IClientInstance.h>
#include <mc/client/gui/GuiData.h>
#include <mc/client/gui/controls/renderers/HudCursorRenderer.h>
#include <mc/client/multiplayer/ClientLevel.h>
#include <mc/client/options/IOptionRegistry.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/client/renderer/screen/MinecraftUIRenderContext.h>
#include <mc/deps/core/math/Color.h>
#include <mc/deps/input/RectangleArea.h>
#include <mc/util/HudElement.h>
#include <mc/world/actor/ActorCategory.h>
#include <mc/world/level/storage/GameRuleId.h>
#include <mc/world/level/storage/GameRules.h>
#include <mc/world/phys/HitResult.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <utility>

namespace dynamiccrosshair {
namespace {

using Json = nlohmann::json;
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;

enum class Shape { OpenCross, OpenDiagonal, Cross, Dot, Square, Brackets };

struct Style {
    Shape shape;
    unsigned color;
    float size;
};

struct Config {
    bool enabled = true;
    Style normal{Shape::OpenCross, 0xFFFFFF, 7};
    Style target{Shape::OpenDiagonal, 0xFFFFFF, 9};
};

const Json DefaultConfig{
    {"enabled", true},
    {"normal", {{"shape", "open_cross"}, {"color", "#FFFFFF"}, {"size", 7}}},
    {"target", {{"shape", "open_diagonal"}, {"color", "#FFFFFF"}, {"size", 9}}},
};

Style readStyle(Json const& json, Style style) {
    if (!json.is_object()) return style;

    if (auto value = json.find("shape"); value != json.end() && value->is_string()) {
        auto const& name = value->get_ref<std::string const&>();
        if (name == "open_cross") style.shape = Shape::OpenCross;
        else if (name == "open_diagonal") style.shape = Shape::OpenDiagonal;
        else if (name == "cross") style.shape = Shape::Cross;
        else if (name == "dot") style.shape = Shape::Dot;
        else if (name == "square") style.shape = Shape::Square;
        else if (name == "brackets") style.shape = Shape::Brackets;
    }
    if (auto value = json.find("color"); value != json.end() && value->is_string()) {
        std::string_view hex = value->get_ref<std::string const&>();
        if (hex.size() == 7 && hex.front() == '#') {
            hex.remove_prefix(1);
            unsigned color{};
            auto const* end = hex.data() + hex.size();
            auto const result = std::from_chars(hex.data(), end, color, 16);
            if (result.ec == std::errc{} && result.ptr == end) style.color = color;
        }
    }
    if (auto value = json.find("size"); value != json.end() && value->is_number()) {
        style.size = static_cast<float>(std::clamp(value->get<double>(), 5.0, 31.0));
    }
    return style;
}

class Settings {
    std::filesystem::path path_;
    ll::io::Logger* logger_ = nullptr;
    std::filesystem::file_time_type lastSeen_ = std::filesystem::file_time_type::min();
    Clock::time_point nextCheck_{};
    Config config_{};

public:
    void open(std::filesystem::path path, ll::io::Logger& logger) {
        logger_ = &logger;
        path_ = std::move(path);
        if (!std::filesystem::exists(path_)) {
            std::filesystem::create_directories(path_.parent_path());
            std::ofstream file(path_);
            file.exceptions(std::ios::failbit | std::ios::badbit);
            file << DefaultConfig.dump(2) << '\n';
            file.close();
        }
    }

    Config const& current() {
        auto const now = Clock::now();
        if (path_.empty() || now < nextCheck_) return config_;
        nextCheck_ = now + 500ms;

        std::error_code error;
        auto const modified = std::filesystem::last_write_time(path_, error);
        if (error || modified == lastSeen_) return config_;
        auto const size = std::filesystem::file_size(path_, error);
        if (error || size > 16 * 1024) return config_;

        std::ifstream file(path_);
        if (!file.is_open()) return config_;
        auto const json = Json::parse(file, nullptr, false);
        lastSeen_ = modified;
        if (!json.is_object()) {
            logger_->warn("Ignoring invalid config.json. Keeping the current settings.");
            return config_;
        }

        Config next{};
        if (auto enabled = json.find("enabled"); enabled != json.end() && enabled->is_boolean()) {
            next.enabled = enabled->get<bool>();
        }
        if (auto normal = json.find("normal"); normal != json.end()) next.normal = readStyle(*normal, next.normal);
        if (auto target = json.find("target"); target != json.end()) next.target = readStyle(*target, next.target);
        config_ = next;
        return config_;
    }
};

Settings settings;

bool hasAttackTarget(LocalPlayer const& player, ClientLevel& level) {
    auto const& hit = level.getHitResult();
    if (hit.mType != HitResultType::Entity) return false;
    auto const* target = hit.getEntity();
    if (!target || target == &player || !target->isAlive() || target->isSpectator()) return false;

    bool const isPlayer = target->hasCategory(ActorCategory::Player);
    GameRuleId const pvp{static_cast<int>(GameRules::GameRulesIndex::Pvp)};
    if (isPlayer && (target->isCreative() || !level.getGameRules().getBool(pvp, true))) return false;
    return (isPlayer || target->hasCategory(ActorCategory::Mob)) && player.canAttack(*target);
}

void drawCrosshair(MinecraftUIRenderContext& ctx, float x, float y, Style const& style) {
    mce::Color const color{style.color};
    float const radius = style.size / 2;
    float const stroke = std::max(1.0f, std::round(style.size / 9));
    float const halfStroke = stroke / 2;
    auto fill = [&](float left, float top, float right, float bottom, float opacity = 1.0f) {
        RectangleArea rect;
        rect._x0 = x + left;
        rect._x1 = x + right;
        rect._y0 = y + top;
        rect._y1 = y + bottom;
        ctx.fillRectangle(rect, color, opacity);
    };

    switch (style.shape) {
    case Shape::OpenCross: {
        constexpr float gap = 1.5f;
        constexpr float opacity = 0.8f;
        fill(-radius, -0.5f, -gap, 0.5f, opacity);
        fill(gap, -0.5f, radius, 0.5f, opacity);
        fill(-0.5f, -radius, 0.5f, -gap, opacity);
        fill(-0.5f, gap, 0.5f, radius, opacity);
        break;
    }
    case Shape::OpenDiagonal: {
        constexpr float opacity = 0.8f;
        for (float inner = 1.5f; inner < radius; inner += 1.0f) {
            float const outer = std::min(inner + 1.0f, radius);
            fill(-outer, -outer, -inner, -inner, opacity);
            fill(inner, -outer, outer, -inner, opacity);
            fill(-outer, inner, -inner, outer, opacity);
            fill(inner, inner, outer, outer, opacity);
        }
        break;
    }
    case Shape::Cross:
        fill(-radius, -halfStroke, radius, halfStroke);
        fill(-halfStroke, -radius, halfStroke, radius);
        break;
    case Shape::Dot: {
        float const dot = std::max(1.0f, std::round(style.size / 3)) / 2;
        fill(-dot, -dot, dot, dot);
        break;
    }
    case Shape::Square:
        fill(-radius, -radius, radius, -radius + stroke);
        fill(-radius, radius - stroke, radius, radius);
        fill(-radius, -radius + stroke, -radius + stroke, radius - stroke);
        fill(radius - stroke, -radius + stroke, radius, radius - stroke);
        break;
    case Shape::Brackets:
        fill(-radius, -radius, -radius + stroke, radius);
        fill(radius - stroke, -radius, radius, radius);
        fill(-radius, -radius, -radius / 2, -radius + stroke);
        fill(-radius, radius - stroke, -radius / 2, radius);
        fill(radius / 2, -radius, radius, -radius + stroke);
        fill(radius / 2, radius - stroke, radius, radius);
        break;
    }
}

std::atomic_uint inFlight{0};

struct RenderCall {
    RenderCall() { inFlight.fetch_add(1); }
    ~RenderCall() {
        if (inFlight.fetch_sub(1) == 1) inFlight.notify_all();
    }
};

LL_TYPE_INSTANCE_HOOK(
    CrosshairRenderHook,
    ll::memory::HookPriority::Normal,
    HudCursorRenderer,
    &HudCursorRenderer::$render,
    void,
    MinecraftUIRenderContext& ctx,
    IClientInstance& client,
    UIControl& owner,
    int layer
) {
    RenderCall const renderCall;
    auto const& config = settings.current();
    auto const* player = client.getLocalPlayer();
    auto* level = client.getLevel();
    if (!config.enabled || !player || !level || client.isShowingMenu() || client.getCameraActor() != player ||
        client.getOptions().getPlayerViewPerspective() != 0 || client.getOptions().getHideHud()) {
        return origin(ctx, client, owner, layer);
    }
    auto const guiData = client.getGuiData();
    auto const* gui = guiData.get().get();
    if (!gui || !gui->isHudElementVisible(HudElement::Crosshair)) {
        return origin(ctx, client, owner, layer);
    }

    auto const bounds = ctx.getFullClippingRectangle();
    if (bounds._x1 <= bounds._x0 || bounds._y1 <= bounds._y0) return origin(ctx, client, owner, layer);

    auto const& style = !player->isSpectator() && hasAttackTarget(*player, *level) ? config.target : config.normal;
    drawCrosshair(ctx, (bounds._x0 + bounds._x1) / 2, (bounds._y0 + bounds._y1) / 2, style);
}

struct Mod {
    bool hooked_ = false;

    bool load() {
        auto mod = ll::mod::NativeMod::current();
        try {
            settings.open(mod->getConfigDir() / "config.json", mod->getLogger());
        } catch (std::exception const& error) {
            mod->getLogger().warn("Could not create Dynamic Crosshair config: {}", error.what());
        }
        return true;
    }

    bool enable() {
        if (hooked_) return true;
        auto& logger = ll::mod::NativeMod::current()->getLogger();
        try {
            int const result = CrosshairRenderHook::hook();
            if (result == 0) {
                hooked_ = true;
                return true;
            }
            logger.error("Could not install the HUD cursor renderer hook (code {}).", result);
        } catch (std::exception const& error) {
            logger.error("Could not install the HUD cursor renderer hook: {}", error.what());
        } catch (...) {
            logger.error("Could not install the HUD cursor renderer hook: unknown exception.");
        }
        return false;
    }

    bool disable() {
        if (!hooked_) return true;
        auto& logger = ll::mod::NativeMod::current()->getLogger();
        try {
            if (!CrosshairRenderHook::unhook()) {
                logger.error("Could not remove the HUD cursor renderer hook.");
                return false;
            }
        } catch (std::exception const& error) {
            logger.error("Could not remove the HUD cursor renderer hook: {}", error.what());
            return false;
        } catch (...) {
            logger.error("Could not remove the HUD cursor renderer hook: unknown exception.");
            return false;
        }
        for (auto active = inFlight.load(); active != 0; active = inFlight.load()) {
            inFlight.wait(active);
        }
        hooked_ = false;
        return true;
    }
};

Mod mod;

} // namespace
} // namespace dynamiccrosshair

LL_REGISTER_MOD(dynamiccrosshair::Mod, dynamiccrosshair::mod);
