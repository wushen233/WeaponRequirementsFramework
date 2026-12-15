#pragma once

namespace WRF {
    class Config;
    namespace FusionSettings {
        void Register();
        void Read(Config& config);
    }
}
