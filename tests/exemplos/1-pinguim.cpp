#include <iostream>
#include <vector>

#define LIMITE 0x1F

// Um pinguim que conta peixes
class Pinguim {
public:
    explicit Pinguim(std::string nome) : nome(nome) {}

    /* Soma tudo o que ele pescou */
    int total() const {
        int total = 0;
        for (int peixe : peixes) {
            total += peixe;
        }
        return total;
    }

    std::vector<int> peixes{1, 2, 3};
    std::string nome;
};

int main() {
    Pinguim p("Tux");
    if (p.total() > LIMITE || p.nome[0] == 'X') {
        std::cout << "Barriga cheia!\n";
    }
    std::cout << p.nome << " tem " << p.total() << " peixes\n";
    return 0;
}
