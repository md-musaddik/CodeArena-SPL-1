#pragma once

namespace codearena::teacher_cli {

class TeacherApp;

class AuthMenu {
public:
    explicit AuthMenu(TeacherApp& app);

    void handleRegisterTeacher();
    void handleLogin();
    void handleLogout();

private:
    TeacherApp& app_;
};

} // namespace codearena::teacher_cli
