package nerwowiec;

import java.util.Iterator;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Semaphore;
import java.util.concurrent.atomic.AtomicInteger;

public class BotContainer implements Runnable
{
    private List<Integer> hand;
    private Iterator<Integer> stack;
    private List<AtomicInteger> uncovered;
    private Player player;
    private List<RecordedMove> records;
    private CountDownLatch latch;

    public BotContainer(List<Integer> hand, Iterator<Integer> stack,
                        List<AtomicInteger> uncovered, Player player,
                        List<RecordedMove> records, CountDownLatch latch) {
        this.hand = hand;
        this.stack = stack;
        this.uncovered = uncovered;
        this.player = player;
        this.records = records;
        this.latch = latch;
    }

    @Override
    public void run() {
        while (true) {
            if (!stack.hasNext()) {
                latch.countDown();
                break;
            }

            int nPlayers = uncovered.size();
            int[] uncoveredSnapshot = new int[nPlayers];

            for (int i = 0; i < nPlayers; i++) {

            Player.Move chosenMove = player.chooseMove(hand.toArray(new int[0]),
                    uncovered.toArray());
        }
    }
}
