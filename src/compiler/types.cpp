/*
MIT License

Copyright (c) 2026 Dylan Sparks

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/

#include "types.hpp"

#include "resolver.hpp"
#include "word.hpp"
#include "var.hpp"

template<class... Ts> struct bind_overload : Ts... { using Ts::operator()...; };
template<class... Ts> bind_overload(Ts...) -> bind_overload<Ts...>;

namespace uni {
    std::string_view getBindName(name_bind_t binding) {
        return std::visit(bind_overload{
            [](Variable* var) { return var->name; },
            [](Word* word) { return word->name; },
            [](Def* def) { return def->name; }
        }, binding);
    }

    std::optional<Type> resolveTypeName(std::string_view name) {
        if(name == "int")
            return UNI_TYPE_INT;
        else if(name == "float")
            return UNI_TYPE_FLOAT;
        else if(name == "string")
            return UNI_TYPE_STRING;

        return std::nullopt;
    }

    std::string getTypeName(const Type& type) {
        switch(type.kind) {
            case TypeKind::UNI_KIND_INT:    return "int";
            case TypeKind::UNI_KIND_FLOAT:  return "float";
            case TypeKind::UNI_KIND_STRING: return "string";

            case TypeKind::UNI_KIND_NUM:    return "num";
            case TypeKind::UNI_KIND_VAR:    return "var";
        }
    }
}
