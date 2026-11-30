#ifndef ICATEGORYREPOSITORY_H
#define ICATEGORYREPOSITORY_H
#include <string>
#include <vector>
#include "models/category.h"

class ICategoryRepository
{
public:
    virtual ~ICategoryRepository() = default;
    // All valid categories from PCategory.txt
    virtual std::vector<Category> getAll() = 0;
    // Returns true and fills out if the id exists
    virtual bool findById(const std::string& id, Category& out) = 0;
    // Returns false and fills error if the category is invalid or the id already exists
    virtual bool add(const Category& category, std::string& error) = 0;
    // Changes name and acronym of an existing id
    virtual bool update(const Category& category, std::string& error) = 0;
    // The id the next new category gets: the next multiple of 10 after the biggest id
    // (the first one is 10, after 70 comes 80). Returns "" if all ids from 10 to 99 are used.
    virtual std::string nextCategoryId() = 0;
};

#endif