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

#include <iostream>
#include <memory>

#include "lexer.hpp"
#include "types.hpp"

namespace uni {
    enum class OpType {
        UNI_OP_PUSH_INT,
        UNI_OP_PUSH_FLOAT,
        UNI_OP_PUSH_STR,
        UNI_OP_WORD,
        UNI_OP_BLOCK,
        UNI_OP_IF,
        UNI_OP_WHILE,
        UNI_OP_DEF,
        UNI_OP_LET,
        UNI_OP_STORE,
        UNI_OP_FUNC
    };

    struct Op {
        OpType type;
        size_t line;

        virtual ~Op() = default;

        inline std::unique_ptr<Op> clone(std::optional<size_t> line) const {
            return clone_impl(line);
        }

        inline std::unique_ptr<Op> clone() const {
            return clone_impl(std::nullopt);
        }

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(std::optional<size_t> line) const {
            return nullptr;
        }

        template<typename T>
        inline std::unique_ptr<T> clone_base(std::optional<size_t> line) const {
            std::unique_ptr<T> op = std::make_unique<T>();
            clone_populate(*op, line);
            return op;
        }

    private:
        inline void clone_populate(Op& op, std::optional<size_t> line) const {
            op.type = type;
            op.line = line? line.value() : this->line;
        }
    };

    struct OpPushInt : Op {
        int64_t value;

        virtual ~OpPushInt() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpPushInt>(line);
            op->value = value;

            return op;
        }
    };

    struct OpPushFloat : Op {
        double value;

        virtual ~OpPushFloat() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpPushFloat>(line);
            op->value = value;

            return op;
        }
    };

    struct OpPushStr : Op {
        std::string value;
        size_t global_idx = 0;

        virtual ~OpPushStr() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpPushStr>(line);
            op->value = value;

            return op;
        }
    };

    struct OpWord : Op {
        std::string_view name;
        name_bind_t target;

        virtual ~OpWord() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpWord>(line);
            op->name = name;

            return op;
        }
    };

    struct OpBlock : Op {
        std::vector<std::unique_ptr<Op>> items;

        virtual ~OpBlock() = default;

        inline std::unique_ptr<OpBlock> cloneItems(std::optional<size_t> line) const {
            auto op = clone_base<OpBlock>(line);
            for(const auto& item : items) {
                auto new_item = item->clone(line);
                if(!new_item) return nullptr;
                op->items.push_back(std::move(new_item));
            }

            return op;
        }

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            return cloneItems(line);
        }
    };

    struct OpIf : Op {
        std::unique_ptr<OpBlock> then_body;
        std::unique_ptr<OpBlock> else_body;

        virtual ~OpIf() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpIf>(line);

            op->then_body = then_body->cloneItems(line);
            if(!op->then_body) return nullptr;

            if(else_body) {
                op->else_body = else_body->cloneItems(line);
                if(!op->else_body) return nullptr;
            } else {
                op->else_body = nullptr;
            }

            return op;
        }
   };

    struct OpWhile : Op {
        std::unique_ptr<OpBlock> cond;
        std::unique_ptr<OpBlock> loop;

        virtual ~OpWhile() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpWhile>(line);

            op->cond = cond->cloneItems(line);
            if(!op->cond) return nullptr;

            op->loop = loop->cloneItems(line);
            if(!op->loop) return nullptr;

            return op;
        }
    };

    struct OpDef : Op {
        std::string_view name;
        std::unique_ptr<OpBlock> body;

        virtual ~OpDef() = default;
    };

    struct OpLet : Op {
        std::string_view name;
        std::string_view type_name;
        std::unique_ptr<OpBlock> init;
        bool is_mut;
        Variable* target = nullptr;

        virtual ~OpLet() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpLet>(line);
            op->name = name;
            op->type_name = type_name;
            op->is_mut = is_mut;

            if(init) {
                op->init = init->cloneItems(line);
                if(!op->init) return nullptr;
            } else {
                op->init = nullptr;
            }

            return op;
        }
    };

    struct OpStore : Op {
        std::string_view name;
        Variable* target = nullptr;

        virtual ~OpStore() = default;

    protected:
        inline virtual std::unique_ptr<Op> clone_impl(
            std::optional<size_t> line
        ) const override {
            auto op = clone_base<OpStore>(line);
            op->name = name;

            return op;
        }
    };

    struct OpFunc : Op {
        struct FuncArg {
            std::string_view name;
            std::string_view type_name;
            Variable* var = nullptr;
        };

        std::string_view name;
        std::vector<FuncArg> args;
        std::vector<std::string_view> rets;
        std::unique_ptr<OpBlock> body;
        Word* word = nullptr;

        virtual ~OpFunc() = default;
    };

    class Parser {
    public:
        Parser(std::vector<Token> tokens);

        Token peek() const;
        Token advance();
        bool expect(TokenType type);

        std::unique_ptr<Op> parseOne();
        std::unique_ptr<OpBlock> parseBlock();
        std::unique_ptr<OpBlock> parseProgram();

    private:
        std::vector<Token> tokens;
        size_t cursor;
    };

    std::string opToString(const Op* op);
}
