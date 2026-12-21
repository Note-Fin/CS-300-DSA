//============================================================================
// Name        : Project Two
// Author      : Zachary Morris
// Version     : 1.0
// Copyright   : Copyright © 2023 SNHU COCE
// Description : 7-1 Project Two
//============================================================================

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

//----------------------------------------------------------------------------
// Data model
//----------------------------------------------------------------------------

struct Course {
    string courseNumber;              // CSCI300
    string courseTitle;               // Introduction to Algorithms
    vector<string> prerequisites;     // course prerequisites
};

//----------------------------------------------------------------------------
// String helper functions
//----------------------------------------------------------------------------

string trim(const string& text) {
    const string whitespace = " \t\r\n";
    size_t start = text.find_first_not_of(whitespace);
    if (start == string::npos) {
        return "";
    }
    size_t end = text.find_last_not_of(whitespace);
    return text.substr(start, end - start + 1);
}

// case-insensitive

string toUpperCase(string text) {
    for (char& ch : text) {
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    }
    return text;
}

// Splits one line on commas and trims each field.

vector<string> splitLine(const string& line, char delimiter = ',') {
    vector<string> fields;
    string field;
    stringstream lineStream(line);

    while (getline(lineStream, field, delimiter)) {
        fields.push_back(trim(field));
    }

    // Drop empty trailing fields

    while (!fields.empty() && fields.back().empty()) {
        fields.pop_back();
    }
    return fields;
}

//----------------------------------------------------------------------------
// Binary Search Tree of courses
//----------------------------------------------------------------------------

struct Node {
    Course course;
    Node* left;
    Node* right;

    explicit Node(const Course& newCourse)
        : course(newCourse), left(nullptr), right(nullptr) {}
};

class CourseBST {
public:
    CourseBST() : root(nullptr), courseCount(0) {}
    ~CourseBST() { clear(); }

    CourseBST(const CourseBST&) = delete;
    CourseBST& operator=(const CourseBST&) = delete;

    // Inserts a course from file.

    bool insert(const Course& course) {
        if (root == nullptr) {
            root = new Node(course);
            ++courseCount;
            return true;
        }

        Node* current = root;
        while (true) {
            if (course.courseNumber == current->course.courseNumber) {
                return false;
            }
            if (course.courseNumber < current->course.courseNumber) {
                if (current->left == nullptr) {
                    current->left = new Node(course);
                    ++courseCount;
                    return true;
                }
                current = current->left;
            }
            else {
                if (current->right == nullptr) {
                    current->right = new Node(course);
                    ++courseCount;
                    return true;
                }
                current = current->right;
            }
        }
    }

    // Returns a pointer to the course with the given number, or nullptr
    // if it is not in the tree. Lookup is case-insensitive.

    const Course* search(const string& courseNumber) const {
        string target = toUpperCase(courseNumber);
        Node* current = root;
        while (current != nullptr) {
            if (target == current->course.courseNumber) {
                return &current->course;
            }
            current = (target < current->course.courseNumber)
                ? current->left
                : current->right;
        }
        return nullptr;
    }

    // Appends every course to the output vector in alphanumeric order

    void inOrder(vector<const Course*>& output) const {
        inOrder(root, output);
    }

    // Deletes every node and resets the tree to empty.

    void clear() {
        destroy(root);
        root = nullptr;
        courseCount = 0;
    }

    size_t size() const { return courseCount; }
    bool isEmpty() const { return root == nullptr; }

private:
    Node* root;
    size_t courseCount;

    // Recursive helper for in-order traversal.

    void inOrder(Node* node, vector<const Course*>& output) const {
        if (node == nullptr) {
            return;
        }
        inOrder(node->left, output);
        output.push_back(&node->course);
        inOrder(node->right, output);
    }

    // Recursive helper that frees a subtree (post-order).

    void destroy(Node* node) {
        if (node == nullptr) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }
};

//----------------------------------------------------------------------------
// Option 1: Load data structure
//----------------------------------------------------------------------------

// Reads the course file into the BST. Validates that:
//   the file can be opened,
//   each line has at least a course number and title,
//   course numbers are not duplicated,
//   every prerequisite exists as a course in the file.
// Returns true if the data loaded successfully. On any validation error the
// tree is left empty so the program never works with partial or bad data.

bool loadCourses(const string& fileName, CourseBST& courses) {
    ifstream inputFile(fileName);
    if (!inputFile.is_open()) {
        cout << "Error: Cannot open file \"" << fileName << "\"." << endl;
        return false;
    }

    courses.clear();   // replace any previously loaded data
    string line;
    int lineNumber = 0;
    bool valid = true;

    // ---- First pass: read each line, check its format, insert into BST ----

    while (getline(inputFile, line)) {
        ++lineNumber;

        line = trim(line);
        if (line.empty()) {
            continue;   // ignore blank lines
        }

        vector<string> fields = splitLine(line);

        // A valid line needs at least a course number and a title
        if (fields.size() < 2 || fields[0].empty() || fields[1].empty()) {
            cout << "Error (line " << lineNumber
                << "): each course needs a course number and a title." << endl;
            valid = false;
            continue;
        }

        Course course;
        course.courseNumber = toUpperCase(fields[0]);
        course.courseTitle = fields[1];

        // Any remaining fields are prerequisite course numbers

        for (size_t i = 2; i < fields.size(); ++i) {
            course.prerequisites.push_back(toUpperCase(fields[i]));
        }

        // insert() rejects duplicate course numbers

        if (!courses.insert(course)) {
            cout << "Error (line " << lineNumber << "): duplicate course "
                << course.courseNumber << "." << endl;
            valid = false;
        }
    }
    inputFile.close();

    // ---- Second pass: every prerequisite must be a course in the file ----

    vector<const Course*> allCourses;
    courses.inOrder(allCourses);
    for (const Course* course : allCourses) {
        for (const string& prereq : course->prerequisites) {
            if (courses.search(prereq) == nullptr) {
                cout << "Error: prerequisite " << prereq << " for course "
                    << course->courseNumber
                    << " does not exist in the file." << endl;
                valid = false;
            }
        }
    }

    if (!valid) {
        courses.clear();
        cout << "File was not loaded. Please correct errors." << endl;
        return false;
    }
    if (courses.isEmpty()) {
        cout << "Error: the file contains no course data." << endl;
        return false;
    }

    cout << courses.size() << " courses loaded successfully." << endl;
    return true;
}

//----------------------------------------------------------------------------
// Option 2: Print alphanumeric course list
//----------------------------------------------------------------------------

// The BST keeps courses ordered by course number, so an in-order traversal
// returns them sorted lowest to highest; we then print that sorted list.

void printCourseList(const CourseBST& courses) {
    vector<const Course*> sortedCourses;
    courses.inOrder(sortedCourses);

    cout << "Sample schedule:" << endl << endl;
    for (const Course* course : sortedCourses) {
        cout << course->courseNumber << ", " << course->courseTitle << endl;
    }
}

//----------------------------------------------------------------------------
// Option 3: Print information for one course
//----------------------------------------------------------------------------

// Prints the course title and each prerequisite's number and title.

void printCourseInformation(const CourseBST& courses,
    const string& courseNumber) {
    const Course* course = courses.search(courseNumber);
    if (course == nullptr) {
        cout << "Error: course \"" << courseNumber << "\" was not found."
            << endl;
        return;
    }

    cout << course->courseNumber << ", " << course->courseTitle << endl;

    if (course->prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
        return;
    }

    cout << "Prerequisites:" << endl;
    for (const string& prereq : course->prerequisites) {
        const Course* prereqCourse = courses.search(prereq);
        cout << "  " << prereq;
        if (prereqCourse != nullptr) {
            cout << ", " << prereqCourse->courseTitle;
        }
        cout << endl;
    }
}

//----------------------------------------------------------------------------
// Menu
//----------------------------------------------------------------------------

void displayMenu() {
    cout << endl;
    cout << "  1. Load Data Structure." << endl;
    cout << "  2. Print Course List." << endl;
    cout << "  3. Print Course." << endl;
    cout << "  9. Exit" << endl;
    cout << endl;
    cout << "Select one of the above options: ";
}

// Reads a whole line and converts it to a menu choice.
// Returns -1 for anything that is not a single whole number.

int readMenuChoice() {
    string input;
    if (!getline(cin, input)) {
        return 9;   // end of input
    }
    input = trim(input);
    if (input.empty() ||
        !all_of(input.begin(), input.end(),
            [](unsigned char ch) { return isdigit(ch); }) ||
        input.size() > 3) {
        return -1;
    }
    return stoi(input);
}

//----------------------------------------------------------------------------
// main
//----------------------------------------------------------------------------

int main() {
    CourseBST courses;
    bool dataLoaded = false;
    int choice = 0;

    cout << "Welcome to the course planner." << endl;

    while (choice != 9) {
        displayMenu();
        choice = readMenuChoice();

        switch (choice) {
        case 1: {
            cout << "Enter the name of the course data file: ";
            string fileName;
            getline(cin, fileName);
            fileName = trim(fileName);
            if (fileName.empty()) {
                cout << "Error: file name cannot be empty." << endl;
                break;
            }
            // A failed load clears the tree, so the flag must track the result

            dataLoaded = loadCourses(fileName, courses);
            break;
        }
        case 2:
            if (!dataLoaded) {
                cout << "Load the course data first (option 1)."
                    << endl;
                break;
            }
            printCourseList(courses);
            break;

        case 3: {
            if (!dataLoaded) {
                cout << "Load the course data first (option 1)."
                    << endl;
                break;
            }
            cout << "Enter course number: ";
            string courseNumber;
            getline(cin, courseNumber);
            courseNumber = trim(courseNumber);
            if (courseNumber.empty()) {
                cout << "Error: course number cannot be empty." << endl;
                break;
            }
            printCourseInformation(courses, courseNumber);
            break;
        }
        case 9:
            cout << "Thank you" << endl;
            break;

        default:
            cout << "Error: Not a valid option. "
                << "Please enter 1, 2, 3, or 9 to exit." << endl;
            break;
        }
    }

    return 0;
}