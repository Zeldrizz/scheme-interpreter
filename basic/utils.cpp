#include "utils.h"
#include "error.h"

bool IsNumber(const std::shared_ptr<Object>& object) {
    return Is<Number>(object);
}

bool IsCell(const std::shared_ptr<Object>& object) {
    return Is<Cell>(object);
}

bool IsSymbol(const std::shared_ptr<Object>& object) {
    return Is<Symbol>(object);
}

void ConvertObjectToVector(const std::shared_ptr<Object>& object,
                           std::vector<int64_t>& vector_result, int& current_depth) {
    static int64_t null_object_count;

    if (current_depth == 0) {
        null_object_count = 0;
    }

    ++current_depth;

    if (null_object_count == 1) {
        throw RuntimeError("Vector must contain more than one element");
    }

    if (!object) {
        ++null_object_count;
    } else if (IsNumber(object)) {
        vector_result.emplace_back(As<Number>(object)->GetValue());
    } else if (IsCell(object)) {
        auto cell_ptr = As<Cell>(object);
        auto first_element = cell_ptr->GetFirst();
        auto second_element = cell_ptr->GetSecond();

        if (IsCell(first_element)) {
            auto inner_cell_ptr = As<Cell>(first_element);
            auto symbol_object = As<Symbol>(inner_cell_ptr->GetFirst());

            if (!symbol_object) {
                throw RuntimeError("Cell without a leading Symbol in ConvertObjectToVector()");
            }

            int64_t preserved_null_count = null_object_count;

            std::variant<bool, int64_t, std::shared_ptr<Object>> evaluation_result =
                EvaluateSymbol(symbol_object, inner_cell_ptr->GetSecond());

            if (auto int_ptr = std::get_if<int64_t>(&evaluation_result)) {
                vector_result.emplace_back(*int_ptr);
            } else {
                throw RuntimeError(
                    "Evaluation of Cell in ConvertObjectToVector() returned a non-integer value");
            }

            null_object_count = preserved_null_count;
        } else {
            ConvertObjectToVector(first_element, vector_result, current_depth);
        }

        ConvertObjectToVector(second_element, vector_result, current_depth);
    } else {
        throw RuntimeError("Invalid object type encountered in ConvertObjectToVector()");
    }

    --current_depth;
}

bool ValidateSequence(std::function<bool(int64_t, int64_t)> comparator,
                      std::shared_ptr<Object> object) {
    if (!object || IsNumber(object)) {
        return true;
    }

    if (IsCell(object)) {
        std::vector<int64_t> sequence;
        int nesting_depth = 0;
        ConvertObjectToVector(object, sequence, nesting_depth);

        for (size_t idx = 0; idx + 1 < sequence.size(); ++idx) {
            if (!comparator(sequence[idx], sequence[idx + 1])) {
                return false;
            }
        }
        return true;
    }

    throw RuntimeError("ValidateSequence accepts only numbers or nested cells");
}

bool IsList(std::shared_ptr<Object> object) {
    while (IsCell(object)) {
        object = As<Cell>(object)->GetSecond();
    }
    return object == nullptr;
}

std::variant<bool, int64_t, std::shared_ptr<Object>> PerformArithmetic(
    std::function<int64_t(int64_t, int64_t)> operation, std::shared_ptr<Object> object) {

    if (IsNumber(object)) {
        return true;
    }

    if (IsCell(object)) {
        std::vector<int64_t> values;
        int depth_level = 0;
        ConvertObjectToVector(object, values, depth_level);

        if (values.empty()) {
            throw RuntimeError("PerformArithmetic requires non-empty cell lists");
        }

        int64_t result = values[0];
        for (size_t i = 1; i < values.size(); ++i) {
            result = operation(result, values[i]);
        }
        return result;
    }

    throw RuntimeError("PerformArithmetic supports only numbers and cell lists");
}

std::variant<bool, int64_t, std::shared_ptr<Object>> EvaluateBoolCommand(
    std::shared_ptr<Object> args, bool expected_value) {
    if (!args) {
        return !expected_value;
    }

    if (!IsCell(args)) {
        throw RuntimeError("Wrong argument");
    }

    auto current_cell = As<Cell>(args);
    auto first_arg = current_cell->GetFirst();
    auto rest_args = current_cell->GetSecond();

    if (IsCell(first_arg)) {
        return ProcessCellArgument(As<Cell>(first_arg), rest_args, expected_value);
    } else if (IsNumber(first_arg)) {
        return ProcessNumberArgument(As<Number>(first_arg), rest_args, expected_value);
    } else if (IsSymbol(first_arg)) {
        return ProcessSymbolArgument(As<Symbol>(first_arg), rest_args, expected_value);
    } else {
        throw RuntimeError("Unexpected type of argument");
    }
}

std::variant<bool, int64_t, std::shared_ptr<Object>> ProcessCellArgument(
    std::shared_ptr<Cell> cell_arg, std::shared_ptr<Object> rest_args, bool expected_value) {

    auto inner_first = cell_arg->GetFirst();
    auto inner_second = cell_arg->GetSecond();

    if (IsSymbol(inner_first) && As<Symbol>(inner_first)->GetName() == "quote") {
        if (expected_value || !rest_args) {
            return inner_second;
        }
    } else if (IsSymbol(inner_first)) {
        auto eval_result = EvaluateSymbol(As<Symbol>(inner_first), inner_second);

        if (auto bool_result = std::get_if<bool>(&eval_result)) {
            if (*bool_result == expected_value || !rest_args) {
                return *bool_result;
            }
        }
    } else {
        throw RuntimeError("Unable to transform symbol into bolean type");
    }

    return EvaluateBoolCommand(rest_args, expected_value);
}

std::variant<bool, int64_t, std::shared_ptr<Object>> ProcessNumberArgument(
    std::shared_ptr<Number> number_arg, std::shared_ptr<Object> rest_args, bool expected_value) {

    if (expected_value || !rest_args) {
        return number_arg->GetValue();
    }

    return EvaluateBoolCommand(rest_args, expected_value);
}

std::variant<bool, int64_t, std::shared_ptr<Object>> ProcessSymbolArgument(
    std::shared_ptr<Symbol> symbol_arg, std::shared_ptr<Object> rest_args, bool expected_value) {

    auto symbol_name = symbol_arg->GetName();

    if (symbol_name == "#t" && (expected_value || !rest_args)) {
        return true;
    } else if (symbol_name == "#f" && (!expected_value || !rest_args)) {
        return false;
    } else if (symbol_name != "#t" && symbol_name != "#f") {
        throw RuntimeError("Mistakes in boolean commands");
    }

    return EvaluateBoolCommand(rest_args, expected_value);
}

std::variant<bool, int64_t, std::shared_ptr<Object>> EvaluateSymbol(
    std::shared_ptr<Object> symbol_obj, std::shared_ptr<Object> args_obj) {

    auto symbol = As<Symbol>(symbol_obj);
    if (!symbol) {
        throw RuntimeError("The first argument must be a symbol");
    }

    std::string command = symbol->GetName();

    if (command == "number?") {
        return IsCell(args_obj) && IsNumber(As<Cell>(args_obj)->GetFirst());
    }

    if (command == "boolean?") {
        bool is_boolean = false;
        if (IsCell(args_obj)) {
            auto first = As<Cell>(args_obj)->GetFirst();

            if (IsSymbol(first)) {
                std::string name = As<Symbol>(first)->GetName();
                is_boolean = (name == "#t" || name == "#f");
            }
        }
        return is_boolean;
    }

    if (command == "#t") {
        return true;
    }

    if (command == "#f") {
        return false;
    }

    if (command == "not") {
        if (!args_obj) {
            throw RuntimeError("'not' requires arguments");
        }

        if (IsCell(args_obj)) {
            auto first = As<Cell>(args_obj)->GetFirst();
            bool has_second = (As<Cell>(args_obj)->GetSecond() != nullptr);

            if (IsSymbol(first) && As<Symbol>(first)->GetName() == "#f" && !has_second) {
                return true;
            } else if (!has_second) {
                return false;
            } else {
                throw RuntimeError("Invalid arguments provided to 'not'");
            }
        }

        throw RuntimeError("Too many arguments provided to 'not'");
    }

    if (command == "and" || command == "or") {
        bool is_or = (command == "or");
        return EvaluateBoolCommand(args_obj, is_or);
    }

    if (command == "pair?") {
        if (IsCell(args_obj)) {
            auto args_cell = As<Cell>(args_obj);
            auto first_element = args_cell->GetFirst();
            if (IsCell(first_element)) {
                auto first_cell = As<Cell>(first_element);
                if (IsCell(first_cell->GetSecond())) {
                    return true;
                }
            }
        }
        return false;
    }

    if (command == "null?") {
        if (IsCell(args_obj)) {
            auto args_cell = As<Cell>(args_obj);
            auto first_element = args_cell->GetFirst();
            if (IsCell(first_element)) {
                auto first_cell = As<Cell>(first_element);
                if (!first_cell->GetSecond()) {
                    return true;
                }
            }
        }
        return false;
    }

    if (command == "list?") {
        if (IsCell(args_obj)) {
            auto args_cell = As<Cell>(args_obj);
            auto first_element = args_cell->GetFirst();
            if (IsCell(first_element)) {
                auto first_cell = As<Cell>(first_element);
                return IsList(first_cell->GetSecond());
            }
        }
        return false;
    }

    if (command == "=" || command == "<" || command == ">" || command == "<=" || command == ">=") {
        std::function<bool(int64_t, int64_t)> comparator;

        if (command == "=") {
            comparator = [](int64_t a, int64_t b) { return a == b; };
        } else if (command == "<") {
            comparator = [](int64_t a, int64_t b) { return a < b; };
        } else if (command == ">") {
            comparator = [](int64_t a, int64_t b) { return a > b; };
        } else if (command == "<=") {
            comparator = [](int64_t a, int64_t b) { return a <= b; };
        } else if (command == ">=") {
            comparator = [](int64_t a, int64_t b) { return a >= b; };
        }

        return ValidateSequence(comparator, args_obj);
    }

    if (command == "+" || command == "-" || command == "*" || command == "/" || command == "max" ||
        command == "min") {
        std::function<int64_t(int64_t, int64_t)> operation;
        int64_t default_value = 0;
        bool allow_no_args = true;

        if (command == "+") {
            operation = [](int64_t a, int64_t b) { return a + b; };
            default_value = 0;
        } else if (command == "-") {
            operation = [](int64_t a, int64_t b) { return a - b; };
            allow_no_args = false;
        } else if (command == "*") {
            operation = [](int64_t a, int64_t b) { return a * b; };
            default_value = 1;
        } else if (command == "/") {
            operation = [](int64_t a, int64_t b) {
                if (b == 0) {
                    throw RuntimeError("Division by zero is undefined");
                }
                return a / b;
            };
            allow_no_args = false;
        } else if (command == "max") {
            operation = [](int64_t a, int64_t b) { return std::max(a, b); };
            allow_no_args = false;
        } else if (command == "min") {
            operation = [](int64_t a, int64_t b) { return std::min(a, b); };
            allow_no_args = false;
        }

        if (!args_obj) {
            if (allow_no_args) {
                return default_value;
            }
            throw RuntimeError("'" + command + "' requires arguments");
        }

        return PerformArithmetic(operation, args_obj);
    }

    if (command == "abs") {
        if (!args_obj) {
            throw RuntimeError("'abs' requires arguments");
        }

        bool is_valid = IsCell(args_obj) && IsNumber(As<Cell>(args_obj)->GetFirst()) &&
                        !As<Cell>(args_obj)->GetSecond();
        if (is_valid) {
            return std::abs(As<Number>(As<Cell>(args_obj)->GetFirst())->GetValue());
        }
        throw RuntimeError("Too many arguments provided to 'abs'");
    }

    if (command == "cons") {
        if (!IsCell(args_obj)) {
            throw RuntimeError("'cons' requires two arguments");
        }
        auto args_cell = As<Cell>(args_obj);
        auto new_cell = std::make_shared<Cell>();
        new_cell->GetFirst() = args_cell->GetFirst();
        new_cell->GetSecond() = As<Cell>(args_cell->GetSecond())->GetFirst();
        return new_cell;
    }

    if (command == "car") {
        if (!IsCell(args_obj)) {
            throw RuntimeError("'car' requires a pair as an argument");
        }
        auto args_cell = As<Cell>(args_obj);
        auto target_pair = As<Cell>(args_cell->GetFirst());
        if (!target_pair || !target_pair->GetSecond()) {
            throw RuntimeError("'car' received an invalid pair");
        }
        return As<Cell>(target_pair->GetSecond())->GetFirst();
    }

    if (command == "cdr") {
        if (!IsCell(args_obj)) {
            throw RuntimeError("'cdr' requires a pair as an argument");
        }
        auto args_cell = As<Cell>(args_obj);
        auto target_pair = As<Cell>(args_cell->GetFirst());
        if (!target_pair || !target_pair->GetSecond()) {
            throw RuntimeError("'cdr' received an invalid pair");
        }
        return As<Cell>(target_pair->GetSecond())->GetSecond();
    }

    if (command == "list") {
        return args_obj;
    }

    if (command == "list-ref") {
        if (!IsCell(args_obj)) {
            throw RuntimeError("'list-ref' requires two arguments");
        }
        auto args_cell = As<Cell>(args_obj);
        auto list = As<Cell>(args_cell->GetFirst());
        auto index_cell = As<Cell>(args_cell->GetSecond());

        if (!IsNumber(index_cell->GetFirst())) {
            throw RuntimeError("'list-ref' requires a numerical index");
        }

        int64_t pos = As<Number>(index_cell->GetFirst())->GetValue();
        auto current = list->GetSecond();
        int64_t i = 0;

        while (i < pos) {
            if (!current || !IsCell(current)) {
                throw RuntimeError("'list-ref' failed: index out of bounds");
            }
            current = As<Cell>(current)->GetSecond();
            i++;
        }

        if (!current || !IsCell(current)) {
            throw RuntimeError("'list-ref' failed: index out of bounds");
        }

        return As<Cell>(current)->GetFirst();
    }

    if (command == "list-tail") {
        if (!IsCell(args_obj)) {
            throw RuntimeError("'list-tail' requires two arguments");
        }
        auto args_cell = As<Cell>(args_obj);
        auto list = As<Cell>(args_cell->GetFirst());
        auto index_cell = As<Cell>(args_cell->GetSecond());

        if (!IsNumber(index_cell->GetFirst())) {
            throw RuntimeError("'list-tail' requires a numerical index");
        }

        int64_t pos = As<Number>(index_cell->GetFirst())->GetValue();
        if (pos < 0) {
            throw RuntimeError("'list-tail' requires a non-negative index");
        }

        auto current = list->GetSecond();
        int64_t i = 0;

        while (i < pos) {
            if (!current || !IsCell(current)) {
                throw RuntimeError("'list-tail' failed: index out of bounds");
            }
            current = As<Cell>(current)->GetSecond();
            i++;
        }

        return current;
    }

    throw RuntimeError("Unknown command: " + command);
}