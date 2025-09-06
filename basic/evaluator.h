#pragma once

#include <variant>
#include <vector>
#include "object.h"

class Evaluator {
public:
    void Evaluate(const std::shared_ptr<Object>& expression,
                  std::vector<std::shared_ptr<Object>>& results);

private:
    void HandleNumber(const std::shared_ptr<Object>& number_obj,
                      std::vector<std::shared_ptr<Object>>& results);
    void HandleSymbol(const std::shared_ptr<Object>& symbol_obj,
                      std::vector<std::shared_ptr<Object>>& results);
    void HandleCell(const std::shared_ptr<Object>& cell_obj,
                    std::vector<std::shared_ptr<Object>>& results);
    void AppendEvaluationResult(
        const std::variant<bool, int64_t, std::shared_ptr<Object>>& eval_result,
        std::vector<std::shared_ptr<Object>>& results);
};