#ifndef SEARCH_ERROR_H
#define SEARCH_ERROR_H

#include <stdexcept>
#include <string>

class SearchError : public std::runtime_error {
public:
    explicit SearchError(const std::string& message) : std::runtime_error(message) {}
};

#endif
