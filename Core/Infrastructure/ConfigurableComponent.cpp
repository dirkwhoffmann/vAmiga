// -----------------------------------------------------------------------------
// This file is part of vAmiga
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// Licensed under the Mozilla Public License v2
//
// See https://mozilla.org/MPL/2.0 for license information
// -----------------------------------------------------------------------------

#include "vaconfig.h"
#include "ConfigurableComponent.h"
#include "Emulator.h"
#include "Defaults.h"
#include "Option.h"
#include <algorithm>

namespace vamiga {

ConfigurableComponent::ConfigurableComponent(Emulator& ref, isize id) : CoreComponent(ref, id), emulator(ref) { }

void
ConfigurableComponent::resetConfig()
{
    configurableWalk([this](ConfigurableComponent *c) {
        c->resetConfigItems(emulator.defaults, c->objid);
    });
}

void
ConfigurableComponent::resetConfigToFactory(std::vector<Class> exclude)
{
    // Without user settings, every lookup answers with the factory value
    Defaults factory;

    configurableWalk([&](ConfigurableComponent *c) {
        if (c->exportsConfig(exclude)) c->resetConfigItems(factory, c->objid);
    });
}

Configurable *
ConfigurableComponent::routeOption(Opt opt, isize objid)
{
    if (this->objid == objid) {
        for (auto &o : getOptions()) if (o == opt) return this;
    }
    for (auto &c : subComponents) {

        if (auto component = dynamic_cast<ConfigurableComponent *>(c)) {
            if (auto result = component->routeOption(opt, objid); result) return result;
        }
    }

    return nullptr;
}

i64
ConfigurableComponent::getFallback(Opt opt) const
{
    return emulator.defaults.get(opt);
}

void
ConfigurableComponent::exportConfig(const fs::path &path, bool diff, std::vector<Class> exclude) const
{
    auto fs = std::ofstream(path, std::ofstream::binary);

    if (!fs.is_open())
        throw IOError(IOError::FILE_CANT_WRITE);

    exportConfig(fs, diff, exclude);
}

void
ConfigurableComponent::exportConfig(std::ostream &ss, bool diff, std::vector<Class> exclude) const
{
    bool first = true;

    if (exportsConfig(exclude)) {
        
        auto cmd = "try { " + string(shellName());
        
        for (auto &opt: getOptions()) {
            
            auto current = getOption(opt);
            auto fallback = getFallback(opt);
            
            if (!diff || current != fallback) {
                
                if (first) {
                    
                    ss << "# " << description() << std::endl << std::endl;
                    first = false;
                }
                
                auto currentStr = OptionParser::asPlainString(opt, current);
                auto fallbackStr = OptionParser::asPlainString(opt, fallback);
                
                string line = cmd + " set " + OptEnum::key(opt) + " " + currentStr + " }";
                string comment = diff ? fallbackStr : OptEnum::help(opt);
                
                ss << std::setw(40) << std::left << line << " # " << comment << std::endl;
            }
        }
        
        if (!first) ss << std::endl;
    }
    
    for (auto &sub: subComponents) {

        if (auto component = dynamic_cast<ConfigurableComponent *>(sub)) {
            component->exportConfig(ss, diff, exclude);
        }
    }
}

bool
ConfigurableComponent::exportsConfig(const std::vector<Class> &exclude) const
{
    auto type = Class(getDescriptions().at(0).type.value);
    bool excluded = std::find(exclude.begin(), exclude.end(), type) != exclude.end();

    return !excluded && string(shellName()) != "";
}

void
ConfigurableComponent::exportDiff(const fs::path &path, std::vector<Class> exclude) const
{
    exportConfig(path, true, exclude);
}

void
ConfigurableComponent::exportDiff(std::ostream &ss, std::vector<Class> exclude) const
{
    exportConfig(ss, true, exclude);
}

void
ConfigurableComponent::configurableWalk(std::function<void(ConfigurableComponent *)> func)
{
    postorderWalk([&func](CoreComponent *c) {
        if (auto component = dynamic_cast<ConfigurableComponent *>(c)) func(component);
    });
}

}
