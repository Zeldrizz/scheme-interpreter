#include <tokenizer.h>
#include <cctype>
#include "error.h"

bool IsStartSymbol(char c) {
    return std::isalpha(c) || c == '<' || c == '=' || c == '>' || c == '*' || c == '/' ||
           c == '#' || c == '+' || c == '-';
}

bool IsSymbol(char c) {
    return IsStartSymbol(c) || c == '?' || c == '!' || c == '-' || std::isdigit(c);
}

bool SymbolToken::operator==(const SymbolToken& other) const {
    return name == other.name;
}

bool QuoteToken::operator==(const QuoteToken&) const {
    return true;
}

bool DotToken::operator==(const DotToken&) const {
    return true;
}

bool ConstantToken::operator==(const ConstantToken& other) const {
    return value == other.value;
}

Tokenizer::Tokenizer(std::istream* in) : is_end_(false), input_(in) {
    Next();
}

bool Tokenizer::IsEnd() {
    return is_end_;
}

Token Tokenizer::GetToken() {
    return token_;
}

void Tokenizer::Next() {
    if (!is_end_) {
        int peek_symbol = input_->peek();
        while (!input_->eof() && std::isspace(peek_symbol)) {
            input_->get();
            peek_symbol = input_->peek();
        }

        if (peek_symbol == EOF) {
            is_end_ = true;
            return;
        }

        int next_token = input_->peek();

        if (next_token == EOF) {
            is_end_ = true;
            return;
        }

        if (std::isdigit(next_token) || next_token == '+' || next_token == '-') {
            std::string stroke;

            if (next_token == '+' || next_token == '-') {
                char sign = static_cast<char>(next_token);
                input_->get();
                int next_next_token = input_->peek();

                if (std::isdigit(next_next_token)) {
                    stroke += sign;

                    while (std::isdigit(input_->peek())) {
                        stroke += static_cast<char>(input_->get());
                    }

                    try {
                        int number = std::stoi(stroke);
                        token_ = ConstantToken{number};
                    } catch (...) {
                        throw SyntaxError("Incorrect number format");
                    }
                } else {
                    token_ = SymbolToken{std::string(1, sign)};
                    return;
                }
            } else {
                while (std::isdigit(input_->peek())) {
                    stroke += static_cast<char>(input_->get());
                }

                try {
                    int number = std::stoi(stroke);
                    token_ = ConstantToken{number};
                } catch (...) {
                    throw SyntaxError("Incorrect number format");
                }
            }
        } else if (next_token == '(') {
            input_->get();
            token_ = BracketToken::OPEN;
        } else if (next_token == ')') {
            input_->get();
            token_ = BracketToken::CLOSE;
        } else if (next_token == '\'') {
            input_->get();
            token_ = QuoteToken{};
        } else if (next_token == '.') {
            input_->get();
            token_ = DotToken{};
        } else if (next_token == '#') {
            input_->get();
            int next_next_token = input_->peek();

            if (next_next_token == 't') {
                input_->get();
                token_ = SymbolToken{"#t"};
            } else if (next_next_token == 'f') {
                input_->get();
                token_ = SymbolToken{"#f"};
            } else {
                throw SyntaxError("Incorrect token starting with #");
            }
        } else if (IsStartSymbol(static_cast<char>(next_token))) {
            std::string stroke;

            while (IsSymbol(static_cast<char>(input_->peek()))) {
                stroke += static_cast<char>(input_->get());
            }

            token_ = SymbolToken{stroke};
        } else {
            throw SyntaxError("Invalid input");
        }
    }
}