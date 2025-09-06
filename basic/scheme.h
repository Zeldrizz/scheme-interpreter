#pragma once

#include <string>
#include "evaluator.h"
#include "printer.h"

class Interpreter {
public:
    std::string Run(const std::string& string);

private:
    Evaluator evaluator_;
    ObjectPrinter printer_;
};