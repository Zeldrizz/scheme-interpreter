#include "evaluator.h"
#include "error.h"
#include "utils.h"

void Evaluator::Evaluate(const std::shared_ptr<Object>& expression,
                         std::vector<std::shared_ptr<Object>>& results) {
    if (IsNumber(expression)) {
        HandleNumber(expression, results);
    } else if (IsSymbol(expression)) {
        HandleSymbol(expression, results);
    } else if (IsCell(expression)) {
        HandleCell(expression, results);
    } else {
        throw RuntimeError("This type of object is not supported");
    }
}

void Evaluator::HandleNumber(const std::shared_ptr<Object>& number_obj,
                             std::vector<std::shared_ptr<Object>>& results) {
    static int number_counter = 0;
    if (results.empty()) {
        number_counter = 0;
    }
    ++number_counter;
    results.push_back(number_obj);
    if (number_counter > 1) {
        throw RuntimeError("Possible to serialize only 1 number");
    }
}

void Evaluator::HandleSymbol(const std::shared_ptr<Object>& symbol_obj,
                             std::vector<std::shared_ptr<Object>>& results) {
    auto evaluation_result = EvaluateSymbol(symbol_obj, nullptr);
    AppendEvaluationResult(evaluation_result, results);
}

void Evaluator::HandleCell(const std::shared_ptr<Object>& cell_obj,
                           std::vector<std::shared_ptr<Object>>& results) {
    auto cell = As<Cell>(cell_obj);
    auto first_element = cell->GetFirst();

    if (!IsSymbol(first_element)) {
        throw RuntimeError("First element is not a symbol");
    }

    auto symbol = std::static_pointer_cast<Symbol>(first_element);
    if (symbol->GetName() == "quote") {
        results.push_back(cell->GetSecond());
    } else {
        auto evaluation_result = EvaluateSymbol(symbol, cell->GetSecond());
        AppendEvaluationResult(evaluation_result, results);
    }
}

void Evaluator::AppendEvaluationResult(
    const std::variant<bool, int64_t, std::shared_ptr<Object>>& eval_result,
    std::vector<std::shared_ptr<Object>>& results) {
    if (auto bool_ptr = std::get_if<bool>(&eval_result)) {
        results.push_back(*bool_ptr ? std::make_shared<Symbol>("#t")
                                    : std::make_shared<Symbol>("#f"));
    } else if (auto int_ptr = std::get_if<int64_t>(&eval_result)) {
        results.push_back(std::make_shared<Number>(*int_ptr));
    } else if (auto object_ptr = std::get_if<std::shared_ptr<Object>>(&eval_result)) {
        results.push_back(*object_ptr);
    } else {
        throw RuntimeError("This type of object is not supported");
    }
}