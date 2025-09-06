#include "scheme.h"
#include "error.h"
#include "parser.h"
#include <sstream>

std::string Interpreter::Run(const std::string& input) {
    std::stringstream input_stream{input};
    Tokenizer tokenizer{&input_stream};

    std::shared_ptr<Object> parsed_object = Read(&tokenizer);

    if (!tokenizer.IsEnd()) {
        throw SyntaxError("Incorrect syntax in the parser");
    }

    std::vector<std::shared_ptr<Object>> evaluation_results;
    evaluator_.Evaluate(parsed_object, evaluation_results);

    std::string output;
    printer_.PrintObjects(evaluation_results, output);

    return output;
}