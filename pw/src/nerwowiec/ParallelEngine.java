package nerwowiec;

import lab03.examples.CountDown;

import java.time.Duration;
import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.concurrent.ConcurrentHashMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Semaphore;
import java.util.concurrent.atomic.AtomicInteger;

public class ParallelEngine implements Engine {
    @Override
    public List<RecordedMove> playGame(List<Player> players, List<Iterator<Integer>> stacks, Duration timeout) throws InterruptedException {
        int nPlayers = players.size();
        List<AtomicInteger> uncovered = new ArrayList<>(nPlayers);

        // Dane o rozgrywkach pojedynczych graczy są zbierane osobno. Potem
        // będą łączone. Trzeba pilnować, żeby zbieranie danych było robione
        // tak, żeby albo nie wstawiało nowy zapis, albo wstawiało pełny.
        List<List<RecordedMove>> recordLists = new ArrayList<>(nPlayers);

        CountDownLatch latch = new CountDownLatch(nPlayers - 1);

        List<Thread> threads = new ArrayList<>(nPlayers);
    }
}
