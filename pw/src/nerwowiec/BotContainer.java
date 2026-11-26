package nerwowiec;

import java.util.ArrayList;
import java.util.Iterator;
import java.util.List;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.Semaphore;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.IntBinaryOperator;

public class BotContainer implements Runnable
{
    private int[] hand;
    private Iterator<Integer> stack;
    private AtomicInteger[] uncovered;
    private Player player;
    private List<RecordedMove> records;
    private CountDownLatch latch;

    public BotContainer(int[] hand, Iterator<Integer> stack,
                        AtomicInteger[] uncovered, Player player,
                        List<RecordedMove> records, CountDownLatch latch) {
        this.hand = hand;
        this.stack = stack;
        this.uncovered = uncovered;
        this.player = player;
        this.records = records;
        this.latch = latch;
    }

    private class ConditionalUpdator implements IntBinaryOperator {

        @Override
        public int applyAsInt(int prevCard, int newCard) {
            int diffMod = (prevCard - newCard + 13) % 13;
            if ()
        }
    }

    private void handleMove(Player.Move.PlayCard move) {
        int newTopCard = uncovered[move.stackIndex()].accumulateAndGet(
                hand[move.cardIndex()],
                new
        )
    }

    @Override
    public void run() {
        try
        {
            while (true)
            {
                int nPlayers = uncovered.length;
                int[] uncoveredSnapshot = new int[nPlayers];

                for (int i = 0; i < nPlayers; i++) {
                    uncoveredSnapshot[i] = uncovered[i].get();
                }

                Player.Move chosenMove = player.chooseMove(hand, uncoveredSnapshot);

                if (chosenMove == Player.Move.WAIT) continue;

                handleMove((Player.Move.PlayCard) chosenMove);

                if (hand.length == 0) {
                    latch.countDown();
                    break;
                }
            }
        }
        catch (InterruptedException e) {
            return;
        }
    }
}
