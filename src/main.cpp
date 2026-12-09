#include <pl/Mod.hpp>
#include <pl/Logger.hpp>
#include "gl_hooks.hpp"

class CustomBuffersMod {
public:
    bool load(pl::mod::ModContext& context) {
        logger_ = &context.logger();
        logger_->info("CustomBuffers development build loaded");
        return true;
    }

    bool enable(pl::mod::ModContext&) {
        // Hook installation is intentionally not enabled until the exact
        // RenderDragon/MB Loader hook behavior has been reconstructed.
        logger_->warn("CustomBuffers hooks are not implemented in this scaffold.");
        return true;
    }

    bool disable(pl::mod::ModContext&) { return true; }
    bool unload(pl::mod::ModContext&) { return true; }

private:
    pl::log::Logger* logger_{};
};

PL_REGISTER_MOD(CustomBuffersMod, CustomBuffersMod{});
