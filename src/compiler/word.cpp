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

#include "word.hpp"

#include <algorithm>
#include <vector>

#include "emitter.hpp"

namespace uni {
    std::optional<Type> resolveTypeName(std::string_view name) {
        if(name == "int")
            return UNI_TYPE_INT;
        else if(name == "float")
            return UNI_TYPE_FLOAT;
        else if(name == "string")
            return UNI_TYPE_STRING;

        return std::nullopt;
    }

    llvm::Type* getLLVMType(llvm::LLVMContext& ctx, const Type& type) {
        switch(type.kind) {
            case TypeKind::UNI_KIND_INT: return llvm::Type::getInt64Ty(ctx);
            case TypeKind::UNI_KIND_FLOAT: return llvm::Type::getDoubleTy(ctx);
            case TypeKind::UNI_KIND_STRING: return llvm::PointerType::get(ctx, 0);

            default: return nullptr;
        }
    }

    llvm::Type* getLLVMType(llvm::LLVMContext& ctx, std::string_view name) {
        auto type_result = resolveTypeName(name);
        if(!type_result) return nullptr;
        return getLLVMType(ctx, type_result.value());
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

    void registerWord(Word word) {
        word_table.push_back(word);
    }

    Word* lookupWord(std::string_view name) {
        auto result = std::find_if(
            word_table.begin(), word_table.end(),
            [name](const Word& word) {
                return word.name == name;
            }
        );

        return (result != word_table.end())? &*result : nullptr;
    }
}

