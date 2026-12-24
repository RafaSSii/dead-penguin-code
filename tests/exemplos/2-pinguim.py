"""Exemplo em Python."""
from dataclasses import dataclass


@dataclass
class Pinguim:
    nome: str
    peixes: list[int]

    def total(self) -> int:
        # soma tudo o que ele pescou
        return sum(self.peixes)


if __name__ == "__main__":
    p = Pinguim("Tux", [1, 2, 3])
    print(f"{p.nome} tem {p.total()} peixes")
