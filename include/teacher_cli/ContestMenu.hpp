#pragma once

namespace codearena::teacher_cli {

class TeacherApp;

class ContestMenu {
public:
    explicit ContestMenu(TeacherApp& app);

    void showContestMenu();

private:
    void handleListContests();
    void handleViewContest();
    void handleCreateContest();
    void handleUpdateContest();
    void handleDeleteContest();
    void handleAttachProblem();
    void handleRemoveProblem();
    void handleUpdateStatus();

    TeacherApp& app_;
};

} // namespace codearena::teacher_cli
