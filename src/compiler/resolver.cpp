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

#include "resolver.hpp"

#include <iostream>
#include <cstdio>

#include "builtins.hpp"

namespace uni {
    NameRegistry::NameRegistry() {
        for(const Word& word : builtin_words) {
            Word* builtin = addWord(word);
            if(!bind(builtin)) {
                std::cerr   << "[ERROR] Duplicate builtin word '" << builtin->name
                            << "'\n";
                exit(-1);
            }
        }
    }

    Variable* NameRegistry::addVariable(Variable var) {
        std::unique_ptr<Variable> value = std::make_unique<Variable>(var);
        Variable* result = value.get();
        m_variables.push_back(std::move(value));
        return result;
    }

    Word* NameRegistry::addWord(Word word) {
        std::unique_ptr<Word> value = std::make_unique<Word>(word);
        Word* result = value.get();
        m_words.push_back(std::move(value));
        return result;
    }

    Def* NameRegistry::addDef(Def def) {
        std::unique_ptr<Def> value = std::make_unique<Def>(std::move(def));
        Def* result = value.get();
        m_defs.push_back(std::move(value));
        return result;
    }

    bool NameRegistry::bind(Variable* var) {
        std::string name(var->name);
        bind_type value = var;
        return bind(name, value);
    }

    bool NameRegistry::bind(Word* word) {
        std::string name(word->name);
        bind_type value = word;
        return bind(name, value);
    }

    bool NameRegistry::bind(Def* def) {
        std::string name(def->name);
        bind_type value = def;
        return bind(name, value);
    }

    bool NameRegistry::bind(std::string name, bind_type value) {
        if(m_registry.find(name) != m_registry.end()) return false;
        m_registry.insert({name, value});
        return true;
    }

    std::optional<NameRegistry::bind_type> NameRegistry::find(std::string name) const {
        auto it = m_registry.find(name);
        if(it == m_registry.end()) return std::nullopt;
        return it->second;
    }
}
