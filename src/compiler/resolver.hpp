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

#pragma once

#include <vector>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <variant>
#include <optional>

#include "var.hpp"
#include "word.hpp"

namespace uni {
    struct Def {
        std::string_view name;
        size_t line;
        std::unique_ptr<OpBlock> body;
    };

    class NameRegistry {
    public:
        using bind_type = std::variant<Variable*, Word*, Def*>;

        NameRegistry();

        Variable* addVariable(Variable var);
        Word* addWord(Word word);
        Def* addDef(Def def);

        bool bind(Variable* var);
        bool bind(Word* word);
        bool bind(Def* def);

        std::optional<bind_type> find(std::string name) const;

    private:
        bool bind(std::string name, bind_type value);

        std::vector<std::unique_ptr<Variable>> m_variables;
        std::vector<std::unique_ptr<Word>> m_words;
        std::vector<std::unique_ptr<Def>> m_defs;

        std::unordered_map<std::string, bind_type> m_registry;
    };
}
