// SPDX-License-Identifier: GPL-2.0-or-later
// Implementacao minimal Android-only de path_util.
// Substitui o path_util.cpp do Eden (602 linhas com #ifdef _WIN32 e __APPLE__).
// So o que vfs.cpp usa: SplitPathComponents, SanitizePath, GetParentPath, GetPathWithoutTop.

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>
#include "common/fs/path_util.h"

namespace Common::FS {

namespace {
template <typename F>
static void ForEachPathComponent(std::string_view filename, F&& cb) {
    const char* component_begin = filename.data();
    const char* const end = component_begin + filename.size();
    for (const char* it = component_begin; it != end; ++it) {
        const char c = *it;
        if (c == '\\' || c == '/') {
            if (component_begin != it) {
                cb(std::string_view{component_begin, it});
            }
            component_begin = it + 1;
        }
    }
    if (component_begin != end) {
        cb(std::string_view{component_begin, end});
    }
}
} // Anonymous namespace

std::vector<std::string_view> SplitPathComponents(std::string_view filename) {
    std::vector<std::string_view> components;
    ForEachPathComponent(filename, [&](auto component) { components.emplace_back(component); });
    return components;
}

std::vector<std::string> SplitPathComponentsCopy(std::string_view filename) {
    std::vector<std::string> components;
    ForEachPathComponent(filename, [&](auto component) { components.emplace_back(component); });
    return components;
}

std::string SanitizePath(std::string_view path_, DirectorySeparator directory_separator) {
    std::string path(path_);

    const char type1 = (directory_separator == DirectorySeparator::BackwardSlash) ? '/' : '\\';
    const char type2 = (directory_separator == DirectorySeparator::BackwardSlash) ? '\\' : '/';

    // Normaliza separadores para type2 (default '/')
    std::replace(path.begin(), path.end(), type1, type2);

    // Colapsa separadores duplicados
    path.erase(std::unique(path.begin(), path.end(),
                           [type2](char c1, char c2) { return c1 == type2 && c2 == type2; }),
               path.end());

    // Resolve componentes "." e ".." (sem escapar do root)
    std::vector<std::string_view> components = SplitPathComponents(path);
    std::vector<std::string_view> resolved;
    resolved.reserve(components.size());

    for (auto component : components) {
        if (component == ".") {
            continue;
        }
        if (component == "..") {
            if (!resolved.empty() && resolved.back() != "..") {
                resolved.pop_back();
            } else {
                resolved.push_back(component);
            }
            continue;
        }
        resolved.push_back(component);
    }

    std::string out;
    const bool absolute = !path.empty() && path.front() == type2;
    if (absolute) {
        out.push_back(type2);
    }
    for (std::size_t i = 0; i < resolved.size(); ++i) {
        if (i > 0) {
            out.push_back(type2);
        }
        out.append(resolved[i]);
    }
    if (out.empty()) {
        out.push_back(type2);
    }
    return out;
}

std::string GetParentPath(std::string_view path) {
    if (path.empty()) {
        return std::string(path);
    }

    const auto name_bck_index = path.rfind('\\');
    const auto name_fwd_index = path.rfind('/');
    std::size_t name_index;

    if (name_bck_index == std::string_view::npos || name_fwd_index == std::string_view::npos) {
        name_index = (std::min)(name_bck_index, name_fwd_index);
    } else {
        name_index = (std::max)(name_bck_index, name_fwd_index);
    }

    return std::string(path.substr(0, name_index));
}

std::string_view GetPathWithoutTop(std::string_view path) {
    if (path.empty()) {
        return path;
    }

    while (path[0] == '\\' || path[0] == '/') {
        path.remove_prefix(1);
        if (path.empty()) {
            return path;
        }
    }

    const auto name_bck_index = path.find('\\');
    const auto name_fwd_index = path.find('/');
    return path.substr((std::min)(name_bck_index, name_fwd_index) + 1);
}

} // namespace Common::FS
