#include "parser.h"
#include <memory>
#include <variant>
#include "error.h"

namespace {
struct TokenVisitor {
    Tokenizer* tokenizer;
    std::shared_ptr<Object> result;

    void operator()(const SymbolToken& token) {
        result = std::make_shared<Symbol>(token.name);
        tokenizer->Next();
    }

    void operator()(const QuoteToken&) {
        tokenizer->Next();
        std::shared_ptr<Cell> cell = std::make_shared<Cell>();
        cell->GetFirst() = std::make_shared<Symbol>("quote");
        cell->GetSecond() = Read(tokenizer);
        result = cell;
    }

    void operator()(const DotToken&) {
        throw SyntaxError("Dot is outside the list!");
    }

    void operator()(const BracketToken& token) {
        if (token == BracketToken::OPEN) {
            tokenizer->Next();
            result = ReadList(tokenizer);
        } else {
            throw SyntaxError("Unexpected ')'!");
        }
    }

    void operator()(const ConstantToken& token) {
        result = std::make_shared<Number>(token.value);
        tokenizer->Next();
    }
};

bool IsDot(const Token& token) {
    return std::holds_alternative<DotToken>(token);
}

bool IsClosedBracket(const Token& token) {
    return std::holds_alternative<BracketToken>(token) &&
           std::get<BracketToken>(token) == BracketToken::CLOSE;
}
}  // namespace

std::shared_ptr<Object> ReadList(Tokenizer* tokenizer) {
    if (tokenizer->IsEnd()) {
        throw SyntaxError("End of input!");
    }

    const Token& token = tokenizer->GetToken();

    if (IsClosedBracket(token)) {
        tokenizer->Next();
        return nullptr;
    }

    auto first_element = Read(tokenizer);

    if (tokenizer->IsEnd()) {
        throw SyntaxError("End of input!");
    }

    const Token& next_token = tokenizer->GetToken();

    if (IsDot(next_token)) {
        tokenizer->Next();
        auto second_element = Read(tokenizer);

        if (tokenizer->IsEnd()) {
            throw SyntaxError("Expected ')'!");
        }

        const Token& next_next_token = tokenizer->GetToken();

        if (!IsClosedBracket(next_next_token)) {
            throw SyntaxError("Expected ')'!");
        }

        tokenizer->Next();
        return std::make_shared<Cell>(first_element, second_element);
    } else {
        auto second_element = ReadList(tokenizer);
        return std::make_shared<Cell>(first_element, second_element);
    }
}

std::shared_ptr<Object> Read(Tokenizer* tokenizer) {
    if (tokenizer->IsEnd()) {
        throw SyntaxError("End of input!");
    }

    const Token& token = tokenizer->GetToken();

    TokenVisitor visitor{tokenizer, nullptr};
    std::visit(visitor, token);

    return visitor.result;
}