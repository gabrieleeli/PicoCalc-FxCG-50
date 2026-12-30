#pragma once
// Interno del CAS (v1.35.0): le equazioni differenziali (cas_ode.cpp). Un oggetto per calcolo.
#include "cas_internal.hpp"

namespace fx::cas {

class Ode {
public:
    Ode(Machine& machine, std::string variable, std::string function) : m(machine), x(std::move(variable)), y(std::move(function)) {}
    Machine& m;
    const std::string x, y;
    int order{1};
    E shown;                               // l'equazione come l'ha scritta l'utente
    E equation;                            // f(x, y, w_1, w_2) = 0, con w_1 = y', w_2 = y''
    std::string kind;
    std::vector<Detail> trail;             // i passaggi

    E run(const std::vector<E>& initial, const E* known);

    void fact(const std::string& rule, const E& line, const std::string& note = {}, const E& also = nullptr);
    void step(const std::string& rule, const E& line, const std::string& note = {});
    E derivative(const E& f, const std::string& v) const;
    E integral(const std::string& rule, const E& f, const std::string& v);
private:
    E g;                                   // y' = g(x, y)
    E general;
    bool free_(const E& e, const std::string& v) const;
    E without(const E& e, const std::string& v) const;
    E absorb(const E& e, const char* name) const;
    bool residual(const E& f, const E& solution, int order) const;
    bool squareOk(const E& s) const;
    void lost(const E& solution, const E& found);
    E linear(const E& p, const E& q, const std::string& z);
    E fromIntegral(const E& G_, const E& A);
    E separable(const E& a, const E& b);
    E homogeneous(const E& phi);
    E bernoulli(const E& p, const E& q, const E& n);
    E exact(const E& M, const E& N);
    void basis(const E& b, const E& c, bool euler, E& y1, E& y2);
    E variation(const E& y1, const E& y2, const E& q, const E* particular);
    E initial(const E& solution, const std::vector<E>& at);
    E nonlinear();
    void finish(const E& result, bool generalOnly);
};

} // namespace fx::cas
