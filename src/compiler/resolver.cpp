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
#include <cstdlib>
#include <algorithm>
#include <optional>

#include "builtins.hpp"

static bool resolve_block(
    uni::ResolveContext& ctx, uni::OpBlock* block,
    bool inherit_scope = false
);
static bool resolve_op(uni::ResolveContext& ctx, std::unique_ptr<uni::Op>& slot);

static std::optional<uni::name_bind_t> lookup_name(
    const uni::ResolveContext& ctx, std::string_view name
);

static bool resolve_nested_within_def(const uni::ResolveContext& ctx, uni::Op* raw_op); 

namespace uni {
    bool resolve(OpBlock* program, NameRegistry& registry) {
        ResolveContext ctx{
            .registry = registry,
            .scope_start = 0,
            .is_global = true
        };

        if(!resolve_block(ctx, program)) return false;

        if(!lookup_name(ctx, "main")) {
            std::cerr   << "[ERROR] No main function\n";
            return false;
        }

        std::erase_if(
            program->items,
            [](const std::unique_ptr<Op>& op) {
                return op->type == OpType::UNI_OP_DEF;
            }
        );

        return true;
    }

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
        name_bind_t value = var;
        return bind(name, value);
    }

    bool NameRegistry::bind(Word* word) {
        std::string name(word->name);
        name_bind_t value = word;
        return bind(name, value);
    }

    bool NameRegistry::bind(Def* def) {
        std::string name(def->name);
        name_bind_t value = def;
        return bind(name, value);
    }

    bool NameRegistry::bind(std::string name, name_bind_t value) {
        if(m_registry.find(name) != m_registry.end()) return false;
        m_registry.insert({name, value});
        return true;
    }

    std::optional<name_bind_t> NameRegistry::find(const std::string& name) const {
        auto it = m_registry.find(name);
        if(it == m_registry.end()) return std::nullopt;
        return it->second;
    }

    std::optional<name_bind_t> NameRegistry::find(std::string_view name) const {
        return find(std::string(name));
    }
}

static bool resolve_op(uni::ResolveContext& ctx, std::unique_ptr<uni::Op>& slot) {
    uni::Op* raw_op = slot.get();

    if(ctx.is_global && !(
        raw_op->type == uni::OpType::UNI_OP_DEF ||
        raw_op->type == uni::OpType::UNI_OP_LET ||
        raw_op->type == uni::OpType::UNI_OP_FUNC
    )) {
        std::cerr   << "[ERROR] (line " << raw_op->line
                    << ") Only 'func', 'def', and 'let' "
                    << "are allowed at the top level\n";
        return false;
    }

    switch(raw_op->type) {
        case uni::OpType::UNI_OP_PUSH_INT:
        case uni::OpType::UNI_OP_PUSH_FLOAT:
        case uni::OpType::UNI_OP_PUSH_STR: return true;

        case uni::OpType::UNI_OP_WORD: {
            auto op = dynamic_cast<uni::OpWord*>(raw_op);

            auto lookup_result = lookup_name(ctx, op->name);
            if(!lookup_result) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Unknown word '" << op->name
                            << "'\n";
                return false;
            }
            uni::name_bind_t value = lookup_result.value();

            if(std::holds_alternative<uni::Def*>(value)) {
                uni::Def* def = std::get<uni::Def*>(value);
                auto name = def->name;
                auto line = def->line;

                if(std::find(
                    ctx.expansions.begin(), ctx.expansions.end(), def
                ) != ctx.expansions.end()) {
                    std::cerr   << "[ERROR] (line " << line
                                << ") Recursive word '" << name
                                << "' is not allowed\n";
                    return false;
                }

                auto block = def->body->cloneItems(raw_op->line);
                if(!block) {
                    std::cerr   << "[ERROR] (line " << raw_op->line
                                << ") Failed to clone '" << name
                                << "' word definition\n";
                    return false;
                }

                ctx.expansions.push_back(def);
                if(!resolve_block(ctx, block.get(), true)) return false;
                ctx.expansions.pop_back();

                slot = std::move(block);
                return true;
            }

            op->target = value;
            return true;
        }

        case uni::OpType::UNI_OP_BLOCK: {
            auto op = dynamic_cast<uni::OpBlock*>(raw_op);
            return resolve_block(ctx, op);
        }

        case uni::OpType::UNI_OP_IF: {
            auto op = dynamic_cast<uni::OpIf*>(raw_op);

            if(!resolve_block(ctx, op->then_body.get())) return false;
            if(op->else_body) return resolve_block(ctx, op->else_body.get());

            return true;
        }

        case uni::OpType::UNI_OP_WHILE: {
            auto op = dynamic_cast<uni::OpWhile*>(raw_op);

            if(!resolve_block(ctx, op->cond.get())) return false;
            return resolve_block(ctx, op->loop.get());
        }

        case uni::OpType::UNI_OP_DEF: {
            auto op = dynamic_cast<uni::OpDef*>(raw_op);

            if(!ctx.is_global) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Non-global word definitions are not allowed\n";
                return false;
            }

            if(lookup_name(ctx, op->name)) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Duplicate word '" << op->name << "'\n";
                return false;
            }

            if(op->name == "main") {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") 'main' must be declared as a function\n";
                return false;
            }

            if(!resolve_nested_within_def(ctx, op->body.get())) return false;

            uni::Def* def = ctx.registry.addDef({
                .name = op->name,
                .line = raw_op->line,
                .body = std::move(op->body)
            });
            ctx.registry.bind(def);     // Don't need to check it because
                                        // duplicate check already happened

            return true;
        }

        case uni::OpType::UNI_OP_LET: {
            auto op = dynamic_cast<uni::OpLet*>(raw_op);

            if(ctx.is_global && op->name == "main") {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") 'main' must be declared as a function\n";
                return false;
            }

            auto bind_type_result = uni::resolveTypeName(op->type_name);
            if(!bind_type_result) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Unknown type name for variable: '"
                            << op->type_name << "'\n";
                return false;
            }
            uni::Type bind_type = bind_type_result.value();

            if(op->init) {
                bool old_globality = ctx.is_global;
                ctx.is_global = false;
                if(!resolve_block(ctx, op->init.get())) return false;
                ctx.is_global = old_globality;
            }

            uni::Variable* var = ctx.registry.addVariable({
                .name = op->name,
                .type = bind_type,
                .is_mut = op->is_mut,
                .is_global = ctx.is_global
            });

            if(ctx.is_global) {
                if(!ctx.registry.bind(var)) {
                    std::cerr   << "[ERROR] (line " << raw_op->line
                                << ") Duplicate word '" << op->name << "'\n";
                    return false;
                }
            } else {
                if(std::find_if(
                    ctx.locals.begin() + ctx.scope_start, ctx.locals.end(),
                    [op](const uni::name_bind_t& bind) {
                        return op->name == uni::getBindName(bind);
                    }
                ) != ctx.locals.end()) {
                    std::cerr   << "[ERROR] (line " << raw_op->line
                                << ") Duplicate local word '" << op->name << "'\n";
                    return false;
                }

                ctx.locals.push_back(var);
            }

            op->target = var;
            return true;
        }

        case uni::OpType::UNI_OP_STORE: {
            auto op = dynamic_cast<uni::OpStore*>(raw_op);

            auto lookup_result = lookup_name(ctx, op->name);
            if(!lookup_result) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Unknown variable '" << op->name
                            << "'\n";
                return false;
            }
            uni::name_bind_t value = lookup_result.value();

            if(!std::holds_alternative<uni::Variable*>(value)) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Attempted to store into non-variable '"
                            << op->name << "'\n";
                return false;
            }
            uni::Variable* var = std::get<uni::Variable*>(value);

            op->target = var;
            return true;
        }

        case uni::OpType::UNI_OP_FUNC: {
            auto op = dynamic_cast<uni::OpFunc*>(raw_op);

            if(!ctx.is_global) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Non-global functions are not allowed\n";
                return false;
            }

            if(lookup_name(ctx, op->name)) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Duplicate word '" << op->name << "'\n";
                return false;
            }

            std::vector<uni::Type> inputs;
            std::vector<uni::Variable*> args;
            for(auto& arg : op->args) {
                auto type_result = uni::resolveTypeName(arg.type_name);
                if(!type_result) {
                    std::cerr   << "[ERROR] (line " << raw_op->line
                                << ") Unknown type '" << arg.type_name << "'\n";
                    return false;
                }
                uni::Type type = type_result.value();
                inputs.push_back(type);

                if(std::find_if(
                    args.begin(), args.end(),
                    [arg](const uni::Variable* var) {
                        return arg.name == var->name;
                    }
                ) != args.end()) {
                    std::cerr   << "[ERROR] (line " << raw_op->line
                                << ") Duplicate argument name '" << arg.name << "'\n";
                    return false;
                }

                uni::Variable* var = ctx.registry.addVariable({
                    arg.name, type, false, false
                });
                arg.var = var;
                args.push_back(var);
            }

            std::vector<uni::Type> outputs;
            for(const auto& ret : op->rets) {
                auto type_result = uni::resolveTypeName(ret);
                if(!type_result) {
                    std::cerr   << "[ERROR] (line " << raw_op->line
                                << ") Unknown type '" << ret << "'\n";
                    return false;
                }
                uni::Type type = type_result.value();

                outputs.push_back(type);
            }

            if(op->name == "main" && (
                !inputs.empty() || !outputs.empty()
            )) {
                std::cerr   << "[ERROR] (line " << raw_op->line
                            << ") Main function cannot take arguments or return values\n";
                return false;
            }

            uni::Word* word = ctx.registry.addWord({
                op->name,
                inputs, outputs,
                nullptr, nullptr
            });
            ctx.registry.bind(word);        // Don't need to check because
                                            // duplicate check was already done

            size_t start_pos = ctx.scope_start;
            ctx.scope_start = ctx.locals.size();

            for(const auto& arg : args) ctx.locals.push_back(arg);
            ctx.is_global = false;

            if(!resolve_block(ctx, op->body.get(), true)) return false;

            ctx.locals.erase(
                ctx.locals.begin() + ctx.scope_start,
                ctx.locals.end()
            );
            ctx.scope_start = start_pos;
            ctx.is_global = true;

            op->word = word;
            return true;
        }
    }
}

static bool resolve_block(
    uni::ResolveContext& ctx, uni::OpBlock* block, bool inherit_scope
) {
    size_t outer_start;
    if(!inherit_scope) {
        outer_start = ctx.scope_start;
        ctx.scope_start = ctx.locals.size();
    }

    for(auto& op : block->items) {
        if(!resolve_op(ctx, op)) return false;
    }

    if(!inherit_scope) {
        ctx.locals.erase(
            ctx.locals.begin() + ctx.scope_start,
            ctx.locals.end()
        );
        ctx.scope_start = outer_start;
    }

    return true;
}

static std::optional<uni::name_bind_t> lookup_name(
    const uni::ResolveContext& ctx, std::string_view name
) {
    auto local = std::find_if(
        ctx.locals.rbegin(), ctx.locals.rend(),
        [name](const uni::name_bind_t& bind) {
            return name == uni::getBindName(bind);
        }
    );
    if(local != ctx.locals.rend()) return *local;

    return ctx.registry.find(name);
}

static bool resolve_nested_within_def(const uni::ResolveContext& ctx, uni::Op* raw_op) {
    switch(raw_op->type) {
        case uni::OpType::UNI_OP_BLOCK: {
            auto op = dynamic_cast<uni::OpBlock*>(raw_op);
            for(auto& op : op->items){
                if(!resolve_nested_within_def(ctx, op.get())) return false;
            }

            return true;
        }

        case uni::OpType::UNI_OP_IF: {
            auto op = dynamic_cast<uni::OpIf*>(raw_op);

            if(!resolve_nested_within_def(ctx, op->then_body.get())) return false;
            if(op->else_body) {
                if(!resolve_nested_within_def(ctx, op->else_body.get())) return false;
            }

            return true;
        }

        case uni::OpType::UNI_OP_WHILE: {
            auto op = dynamic_cast<uni::OpWhile*>(raw_op);

            if(!resolve_nested_within_def(ctx, op->cond.get())) return false;
            return resolve_nested_within_def(ctx, op->loop.get());
        }

        case uni::OpType::UNI_OP_DEF: {
            std::cerr   << "[ERROR] (line " << raw_op->line
                        << ") Non-global word definitions are not allowed\n";
            return false;
        }

        case uni::OpType::UNI_OP_LET: {
            auto op = dynamic_cast<uni::OpLet*>(raw_op);

            if(op->init) return resolve_nested_within_def(ctx, op->init.get());
            return true;
        }

        case uni::OpType::UNI_OP_FUNC: {
            std::cerr   << "[ERROR] (line " << raw_op->line
                        << ") Non-global functions are not allowed\n";
            return false;
        }

        case uni::OpType::UNI_OP_PUSH_INT:
        case uni::OpType::UNI_OP_PUSH_FLOAT:
        case uni::OpType::UNI_OP_PUSH_STR:
        case uni::OpType::UNI_OP_WORD:
        case uni::OpType::UNI_OP_STORE: return true;
    }
}

