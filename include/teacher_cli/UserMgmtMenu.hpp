#pragma once

namespace codearena::teacher_cli {

class TeacherApp;

class UserMgmtMenu {
public:
    explicit UserMgmtMenu(TeacherApp& app);

    void showUserManagementMenu();
    void showProfileMenu();

private:
    void handleListUsers();
    void handleCreateUser();
    void handleSetUserStatus();
    void handleResetUserPassword();

    void handleViewMyProfile();
    void handleUpdateMyProfile();
    void handleChangeMyPassword();

    TeacherApp& app_;
};

} // namespace codearena::teacher_cli
