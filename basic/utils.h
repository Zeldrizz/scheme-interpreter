#pragma once

#include <functional>
#include <variant>
#include <vector>
#include "object.h"

bool IsNumber(const std::shared_ptr<Object>& object);
bool IsCell(const std::shared_ptr<Object>& object);
bool IsSymbol(const std::shared_ptr<Object>& object);

void ConvertObjectToVector(const std::shared_ptr<Object>& object,
                           std::vector<int64_t>& vector_result, int& current_depth);

bool ValidateSequence(std::function<bool(int64_t, int64_t)> comparator,
                      std::shared_ptr<Object> object);

bool IsList(std::shared_ptr<Object> object);

std::variant<bool, int64_t, std::shared_ptr<Object>> PerformArithmetic(
    std::function<int64_t(int64_t, int64_t)> operation, std::shared_ptr<Object> object);

std::variant<bool, int64_t, std::shared_ptr<Object>> EvaluateBoolCommand(
    std::shared_ptr<Object> args, bool expected_value);

std::variant<bool, int64_t, std::shared_ptr<Object>> ProcessCellArgument(
    std::shared_ptr<Cell> cell_arg, std::shared_ptr<Object> rest_args, bool expected_value);

std::variant<bool, int64_t, std::shared_ptr<Object>> ProcessNumberArgument(
    std::shared_ptr<Number> number_arg, std::shared_ptr<Object> rest_args, bool expected_value);

std::variant<bool, int64_t, std::shared_ptr<Object>> ProcessSymbolArgument(
    std::shared_ptr<Symbol> symbol_arg, std::shared_ptr<Object> rest_args, bool expected_value);

std::variant<bool, int64_t, std::shared_ptr<Object>> EvaluateSymbol(std::shared_ptr<Object> object,
                                                                    std::shared_ptr<Object> second);