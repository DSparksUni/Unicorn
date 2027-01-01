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
#include <optional>

#include "parser.hpp"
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
        NameRegistry();

        Variable* addVariable(Variable var);
        Word* addWord(Word word);
        Def* addDef(Def def);

        bool bind(Variable* var);
        bool bind(Word* word);
        bool bind(Def* def);

        std::optional<name_bind_t> find(const std::string& name) const;
        std::optional<name_bind_t> find(std::string_view name) const;

    private:
        bool bind(std::string name, name_bind_t value);

        std::vector<std::unique_ptr<Variable>> m_variables;
        std::vector<std::unique_ptr<Word>> m_words;
        std::vector<std::unique_ptr<Def>> m_defs;

        std::unordered_map<std::string, name_bind_t> m_registry;
    };

    struct ResolveContext {
        NameRegistry& registry;
        std::vector<name_bind_t> locals;
        size_t scope_start;
        std::vector<Def*> expansions;
        bool is_global;
    };

    bool resolve(OpBlock* program, NameRegistry& registry);
}
