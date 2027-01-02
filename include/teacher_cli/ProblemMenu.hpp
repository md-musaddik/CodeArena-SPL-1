#pragma once

#include <string>

namespace codearena::teacher_cli {

class TeacherApp;

class ProblemMenu {
public:
    explicit ProblemMenu(TeacherApp& app);

    void showProblemMenu();

private:
    void handleListProblems();
    void handleViewProblem();
    void handleCreateProblem();
    void handleUpdateProblem();
    void handleDeleteProblem();
    void showTestCaseMenu();

    void handleListTestCases(const std::string& problemId);
    void handleAddTestCaseInteractive(const std::string& problemId);
    void handleAddTestCaseFromFiles(const std::string& problemId);
    void handleDeleteTestCase(const std::string& problemId);

    TeacherApp& app_;
};

} // namespace codearena::teacher_cli
