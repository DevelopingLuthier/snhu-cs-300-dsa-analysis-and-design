// ProjectTwo.cpp : This project is for SNHU DSA Analysis and Design
// 
// Reads a CSV of courses, validates data, and allows for exploration of courses
// 
// Author: Peter Taylor
//

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cctype>
#include <stdexcept>
#include <algorithm>

//============================================================================
// Forward declarations / helpers
//============================================================================

// Converts string case to uppercase.
static std::string ToUpper(std::string s);

//============================================================================
// Course class
//============================================================================

// Stores data about a course and its prerequisites.
class Course {

public:
    std::string m_id;                   // Course ID (e.g., "CS100")
    std::string m_name;                 // Full course name
    std::vector<std::string> m_prereqs; // List of prerequisite course IDs

    Course() = default;

    Course(const std::string id, const std::string name, const std::vector<std::string> prereqs)
        : m_id(id), m_name(name), m_prereqs(prereqs) {
    }

    // Print ID and name in a single line.
    void PrintIdName() const;

    // Print prerequisite course codes or "None" if there are none.
    void PrintPrereqs();
};

// Node used in binary search tree.
struct Node {
    Course course;
    Node* left;
    Node* right;

    // Default constructor
    Node() : left(nullptr), right(nullptr) {}

    Node(Course aCourse) :
        Node() {
        course = aCourse;
    }
};

// Prints the m_id and m_name of the Course
void Course::PrintIdName() const {
    std::cout << m_id << ", " << m_name << std::endl;
}

// Prints each prerequisite, None if the vector is empty.
void Course::PrintPrereqs() {
    const size_t numberOfPrereqs = m_prereqs.size();

    std::cout << "Prerequisites: ";

    if (numberOfPrereqs == 0) {
        std::cout << "None" << std::endl;
        return;
    }
    
    for (size_t i = 0; i < numberOfPrereqs; i++) {
        
        // If this isn't the first prereq print a comma and space first
        if (i > 0) {
            std::cout << ", ";
        }

        std::cout << m_prereqs.at(i);
    }
}

//============================================================================
// Binary Search Tree class
//============================================================================

// BST keyed by Course.m_id (in-order traversal prints IDs sorted).
class BinarySearchTree {

private:
    // Recursively delete all nodes in the subtree.
    void clear(Node* node);

    // In-order traversal to print all courses.
    void printInOrder(Node* node);

public:
    Node* m_root;

    BinarySearchTree();
    virtual ~BinarySearchTree();

    // Print all courses (sorted by ID).
    void PrintAllCourses();

    // Print a single course by ID; returns true if found.
    bool PrintCourse(std::string id) const;
};

BinarySearchTree::BinarySearchTree() : m_root(nullptr) {}

BinarySearchTree::~BinarySearchTree() {
    this->clear(m_root);
}

void BinarySearchTree::clear(Node* node) {
    if (node == nullptr) {
        return;
    }
    clear(node->left);
    clear(node->right);
    delete node;
}

void BinarySearchTree::PrintAllCourses() {
    this->printInOrder(m_root);
}

void BinarySearchTree::printInOrder(Node* node) {
    if (node != nullptr) {
        printInOrder(node->left);
        node->course.PrintIdName();
        printInOrder(node->right);
    }
}

bool BinarySearchTree::PrintCourse(std::string id) const {
    Node* current = m_root;

    // Simple BST search on course ID (case-insensitive).
    while (current != nullptr) {
        const std::string currentIdUpper = ToUpper(current->course.m_id);
        const std::string targetIdUpper = ToUpper(id);

        if (currentIdUpper == targetIdUpper) {
            current->course.PrintIdName();
            current->course.PrintPrereqs();
            return true;
        }

        if (currentIdUpper > targetIdUpper) {
            current = current->left;
        }
        else {
            current = current->right;
        }
    }
    return false;
}

//============================================================================
// String / parsing helpers
//============================================================================

// Trim leading and trailing whitespace from a string.
static std::string Trim(const std::string& str) {
    size_t start = 0;
    size_t end = str.size();

    while (start < str.size() && isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }
    while (end > start && isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }

    return str.substr(start, end - start);
}

// Parse a CSV into tokens (ID, name, prereqs (optional)).
static std::vector<std::string> ParseLine(const std::string& line) {
    std::string substring;
    std::vector<std::string> parsedLine;
    std::istringstream stream(line);
    char delimiter = ',';

    // Split line into comma-separaed fields
    while (getline(stream, substring, delimiter)) {
        substring = Trim(substring);

        if (!substring.empty()) {
            parsedLine.push_back(substring);
        }
    }

    if (parsedLine.size() < 2) {
        throw std::runtime_error("The following line does not contain course ID and name and was skipped: \'" + line + "\'");
    }
    return parsedLine;
}

// Validate that each prerequisite in course exists in idList.
// idList must be sorted and contain uppercase IDs.
static void ValidateCourseVector(std::vector<std::string>& idList, std::vector<std::string>& course) {
    // If there are no prereqs, course is valid
    if (course.size() < 3) return;

    // Check that each prereq exists in catalog
    for (size_t i = 2; i < course.size(); i++) {
        const std::string prereqUpper = ToUpper(course[i]);

        if (!std::binary_search(idList.begin(), idList.end(), prereqUpper)) {
            throw std::runtime_error("Course ID \'" + course[0] + "\' has an invalid prerequisite \'" + prereqUpper + "\' and was skipped.");
        }
    }
}

// Load CSV file into a sorted vector of valid Course objects.
static std::vector<Course> LoadDataIntoVector(const std::string& path) {
    std::vector<Course> validCourses;
    std::vector<std::vector<std::string>> courseLines;
    std::string nextLine;
    std::vector<std::string> idList;
    int invalidLines = 0;

    std::ifstream ifile(path.c_str());
    
    if (!ifile.is_open()) {
        std::cerr << "Could not open file: " << path << std::endl;
        return {};
    }
    
    // First pass: parse all lines into raw vector-of-vectors.
    while (std::getline(ifile, nextLine)) {
        try {
            courseLines.push_back(ParseLine(nextLine));
        }
        catch (std::runtime_error& e) {
            // Report lines that are too short / malformed and skip them.
            std::cerr << e.what() << std::endl;
            ++invalidLines;
        }
    }
    ifile.close();
    
    // Sort by course ID (first column)
    sort(courseLines.begin(), courseLines.end());

    // Build sorted list of uppercase IDs to use for validation
    for (size_t i = 0; i < courseLines.size(); ++i) {
        const std::string nextId = ToUpper(courseLines.at(i)[0]);
        idList.push_back(nextId);
    }

    // Validate each course entry and create Course objects
    for (size_t i = 0; i < courseLines.size(); i++) {
        std::vector<std::string> courseData = courseLines.at(i);

        try {
            ValidateCourseVector(idList, courseData);
        }
        catch (std::runtime_error& e) {
            // Report invalid courses and skip them.
            std::cerr << e.what() << std::endl;
            ++invalidLines;
            continue;
        }
       
        const std::string id = courseData.at(0);
        const std::string name = courseData.at(1);

        // Extract prereqs, if any, from index 2 onward.
        std::vector<std::string> prereqs;
        if (courseData.size() > 2) {
            prereqs = std::vector<std::string>(courseData.begin() + 2, courseData.end());
        }
        validCourses.emplace_back(id, name, prereqs);
    }
    std::cout << validCourses.size() << " courses loaded with " << invalidLines << " errors." << std::endl;

    return validCourses;
}

// Build a balanced BST from a sorted vector of Course objects.
static Node* BuildTree(const std::vector<Course>& courses, int low, int high) {
    if (low > high) {
        return nullptr;
    }

    const int mid = (low + high) / 2;
    const Course& midCourse = courses.at(mid);

    Node* node = new Node(midCourse);
    node->left = BuildTree(courses, low, mid - 1);
    node->right = BuildTree(courses, mid + 1, high);
    return node;
}

// High-level function to load courses from CSV and return a BST.
static BinarySearchTree* LoadDataIntoBinarySearchTree(const std::string& path) {
    BinarySearchTree* courseTree = new BinarySearchTree;

    const std::vector<Course> validCourses = LoadDataIntoVector(path);

    if (!validCourses.empty()) {
        courseTree->m_root = BuildTree(validCourses, 0, static_cast<int>(validCourses.size()) - 1);
    }

    return courseTree;
}

// Convert a string to uppercase in-place and return it.
static std::string ToUpper(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

//============================================================================
// Input helper
//============================================================================

// Get an integer from std::cin, retrying on invalid input.
static int getIntInput() {
    int inputValue;

    while (true) {
        std::cin >> inputValue;

        if (!std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return inputValue;
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        std::cout << "Invalid input. Please enter a valid number." << std::endl;
    }
}

//============================================================================
// main
//============================================================================

int main(int argc, char* argv[]) {
    // Determine CSV path, either from command line or default file.
    std::string csvPath;
    switch (argc) {
    case 2:
        csvPath = argv[1];
        break;
    default:
        csvPath = "ABCU_Advising_Program_Input.csv";
        break;
    }

    BinarySearchTree* courseTree = nullptr;

    int choice = 0;
    std::string selectedCourse;

    std::cout << "Welcome to the course planner." << std::endl;

    // Main menu loop.
    while (choice != 9) {
        std::cout << std::endl;
        std::cout << "  1. Load Data Structure." << std::endl;
        std::cout << "  2. Print Course List." << std::endl;
        std::cout << "  3. Print Course." << std::endl;
        std::cout << "  9. Exit" << std::endl;
        std::cout << std::endl;
        std::cout << "What would you like to do? ";

        choice = getIntInput();

        switch (choice) {

        case 1:
            std::cout << std::endl;
            std::cout << "Loading courses... " << std::endl;
            delete courseTree;
            courseTree = LoadDataIntoBinarySearchTree(csvPath);
            std::cout << "Finished!" << std::endl;
            break;

        case 2:
            std::cout << std::endl;
            if (courseTree == nullptr) {
                std::cout << "No courses available. Please load courses." << std::endl;
                break;
            }

            std::cout << "Here is a sample schudeule:" << std::endl;
            std::cout << std::endl;
            courseTree->PrintAllCourses();
            break;

        case 3:
            std::cout << std::endl;
            if (courseTree == nullptr) {
                std::cout << "No courses available. Please load courses." << std::endl;
                break;
            }

            std::cout << "What course do you want to know about? ";
            std::cin >> selectedCourse;
            std::cout << std::endl;
            if (courseTree && !courseTree->PrintCourse(selectedCourse)) {
                std::cout << "Course \'" << selectedCourse << "\' not found." << std::endl;
            }
            break;

        case 9:
            // Exit loop.
            break;

        default:
            std::cout << std::endl;
            std::cout << "\'" << choice << "\' is not a valid option." << std::endl;
            break;
        }
    }

    std::cout << std::endl;
    std::cout << "Thank you for using the course planner!" << std::endl;

    delete courseTree;
    courseTree = nullptr;

    return 0;
}
