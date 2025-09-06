#pragma once

#include <memory>
#include <string>
#include <vector>
#include "object.h"

class ObjectPrinter {
public:
    void PrintObjects(const std::vector<std::shared_ptr<Object>>& objects, std::string& output);

private:
    void ProcessCell(const std::shared_ptr<Object>& obj, std::string& result);
    std::string FormatNumber(double value) const;
};