// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "MacosDirectoryApi.hpp"

#include "../../../text/Literals.hpp"
#include "../../PlatformError.hpp"

#include <dlfcn.h>

#include <string_view>

namespace erbsland::system::impl {

using namespace text::literals;

template <typename T>
auto MacosDirectoryApi::symbol(const char *name) const -> T {
    const auto address = dlsym(_foundation.get(), name);
    if (!address) {
        if (const auto *error = dlerror()) {
            throw PlatformError{text::String{std::string_view{error}}};
        }
        throw PlatformError{"A Foundation directory lookup entry point is unavailable."_el};
    }
    return reinterpret_cast<T>(address);
}

MacosDirectoryApi::MacosDirectoryApi() {
    const auto module = dlopen("/System/Library/Frameworks/Foundation.framework/Foundation", RTLD_LOCAL | RTLD_LAZY);
    if (!module) {
        if (const auto *error = dlerror()) {
            throw PlatformError{text::String{std::string_view{error}}};
        }
        throw PlatformError{"The Foundation framework is unavailable for directory lookup."_el};
    }
    _foundation = std::shared_ptr<void>{module, dlclose};
    _search = symbol<decltype(_search)>("NSSearchPathForDirectoriesInDomains");
    _class = symbol<decltype(_class)>("objc_getClass");
    _selector = symbol<decltype(_selector)>("sel_registerName");
    _send = symbol<void *>("objc_msgSend");
}

auto MacosDirectoryApi::directory(const unsigned long directory, const unsigned long domain) const -> path::Path {
    const auto sendObject = reinterpret_cast<id (*)(id, SEL)>(_send);
    const auto pool = sendObject(reinterpret_cast<id>(_class("NSAutoreleasePool")), _selector("new"));
    const auto drain = [this](id value) { reinterpret_cast<void (*)(id, SEL)>(_send)(value, _selector("drain")); };
    const auto scope = std::unique_ptr<objc_object, decltype(drain)>{pool, drain};
    const auto first = sendObject(_search(directory, domain, true), _selector("firstObject"));
    const auto bytes = reinterpret_cast<const char *(*)(id, SEL)>(_send)(first, _selector("fileSystemRepresentation"));
    return bytes ? path::Path::fromPosix(text::String{std::string_view{bytes}}) : path::Path{};
}

}
