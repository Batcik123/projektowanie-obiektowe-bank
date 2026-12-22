from __future__ import annotations

from typing import Callable, Generic, Iterator, TypeVar

T = TypeVar("T")


class Repository(Generic[T]):
    """Klasa generyczna: przechowuje obiekty jednego typu T, np. Repository[Customer] trzyma klientów."""

    def __init__(self) -> None:
        self._items: list[T] = []

    def add(self, item: T) -> None:
        self._items.append(item)

    def remove(self, item: T) -> None:
        self._items.remove(item)

    def get_all(self) -> list[T]:
        # Kopia listy, żeby nikt z zewnątrz nie zmienił zawartości.
        return list(self._items)

    def find(self, condition: Callable[[T], bool]) -> list[T]:
        """Zwraca obiekty, które spełniają warunek (lambdę)."""
        return [item for item in self._items if condition(item)]

    def __len__(self) -> int:
        return len(self._items)

    def __iter__(self) -> Iterator[T]:
        # Pętla idzie po kopii listy, więc w jej trakcie można usuwać elementy.
        return iter(self.get_all())
