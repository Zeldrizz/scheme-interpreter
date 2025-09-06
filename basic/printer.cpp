#include "printer.h"
#include "utils.h"
#include <cmath>
#include <sstream>

std::string ObjectPrinter::FormatNumber(double value) const {
    if (std::floor(value) == value) {
        return std::to_string(static_cast<long long>(value));
    } else {
        std::ostringstream oss;
        oss << value;
        std::string num_str = oss.str();

        num_str.erase(num_str.find_last_not_of('0') + 1, std::string::npos);

        if (num_str.back() == '.') {
            num_str.pop_back();
        }

        return num_str;
    }
}

void ObjectPrinter::PrintObjects(const std::vector<std::shared_ptr<Object>>& objects,
                                 std::string& output) {
    for (size_t i = 0; i < objects.size(); ++i) {
        const auto& obj = objects[i];

        if (IsNumber(obj)) {
            double value = As<Number>(obj)->GetValue();
            std::string number_str = FormatNumber(value);

            if (objects.size() == 1) {
                output += number_str;
            } else if (i == objects.size() - 1) {
                output += " . " + number_str;
            } else {
                output += " " + number_str;
            }

        } else if (IsSymbol(obj)) {
            std::string name = As<Symbol>(obj)->GetName();
            output += name;

        } else if (IsCell(obj)) {
            output += "(";
            ProcessCell(obj, output);
            output += ")";
        } else {
            output += "()";
        }
    }
}

void ObjectPrinter::ProcessCell(const std::shared_ptr<Object>& obj, std::string& result) {
    if (IsSymbol(obj)) {
        result += As<Symbol>(obj)->GetName();
    } else if (IsNumber(obj)) {
        double value = As<Number>(obj)->GetValue();
        result += FormatNumber(value);
    } else if (IsCell(obj)) {
        auto cell = As<Cell>(obj);
        auto first = cell->GetFirst();
        auto second = cell->GetSecond();

        if (!first) {
            result += "()";
        } else {
            ProcessCell(first, result);

            if (IsNumber(second)) {
                result += " . ";
                ProcessCell(second, result);
            } else {
                result += " ";
                ProcessCell(second, result);
            }
        }
    } else {
        if (!result.empty()) {
            result.pop_back();
        }
    }
}