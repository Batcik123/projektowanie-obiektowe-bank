package bank;

import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.function.Predicate;

/** Przechowuje obiekty jednego, dowolnego typu T, np. Repository&lt;Customer&gt;. */
public class Repository<T> implements Iterable<T> {
    private final List<T> items = new ArrayList<>();

    public void add(T item) {
        items.add(item);
    }

    public void remove(T item) {
        items.remove(item);
    }

    /** Kopia tylko do odczytu, żeby nikt z zewnątrz nie zmienił zawartości. */
    public List<T> getAll() {
        return List.copyOf(items);
    }

    /** Zwraca obiekty, które spełniają warunek (lambdę). */
    public List<T> find(Predicate<? super T> condition) {
        return items.stream().filter(condition).toList();
    }

    public int size() {
        return items.size();
    }

    /** Pozwala pisać "for (T item : repository)". Iterujemy po kopii. */
    @Override
    public Iterator<T> iterator() {
        return getAll().iterator();
    }
}
