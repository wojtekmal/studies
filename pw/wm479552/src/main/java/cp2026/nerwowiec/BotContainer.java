package cp2026.nerwowiec;

import java.util.Iterator;
import java.util.List;
import java.util.concurrent.CountDownLatch;

public class BotContainer implements Runnable
{
    private final int id;
    private final List<Integer> hand;
    private final Iterator<Integer> stack;
    private final TopCard[] topCards;
    private final Player player;
    private final List<RecordedMove> records;
    private final CountDownLatch latch;

    public BotContainer(int id, List<Integer> hand, Iterator<Integer> stack,
                        TopCard[] topCards, Player player,
                        List<RecordedMove> records, CountDownLatch latch) {
        this.id = id;
        this.hand = hand;
        this.stack = stack;
        this.topCards = topCards;
        this.player = player;
        this.records = records;
        this.latch = latch;
    }

    private static int[] asArray(List<Integer> integers) {
        return integers.stream().mapToInt(i -> i).toArray();
    }

    private void handleMove(Player.Move.PlayCard move) throws InterruptedException
    {
        if (move.cardIndex() < 0 || move.cardIndex() >= hand.size()) {
            System.err.printf("[%d] illegal move: card index out of range%n", id);
            return;
        }
        if (move.stackIndex() < 0 || move.stackIndex() >= topCards.length) {
            System.err.printf("[%d] illegal move: stack index out of range%n", id);
            return;
        }

        int cardToPlace = hand.get(move.cardIndex());
        int cardIndex = move.cardIndex();
        int stackIndex = move.stackIndex();

        // Possibly throws InterruptedException.
        long timeOfPut = topCards[stackIndex].put(cardToPlace);

        // A return value of -1 means that the move was unsuccessful.
        if (timeOfPut == -1) return;

        if (stack.hasNext()) hand.set(cardIndex, stack.next());
        else hand.remove(cardIndex);

        records.add(new RecordedMove(timeOfPut, id, stackIndex, cardToPlace));
    }

    @Override
    public void run() {
        try
        {
            while (true)
            {
                int nPlayers = topCards.length;
                int[] topCardsSnapshot = new int[nPlayers];

                for (int i = 0; i < nPlayers; i++) {
                    topCardsSnapshot[i] = topCards[i].get();
                }

                Player.Move chosenMove =
                        player.chooseMove(asArray(hand), topCardsSnapshot);

                if (chosenMove == Player.Move.WAIT) continue;
                handleMove((Player.Move.PlayCard) chosenMove);

                if (Thread.interrupted()) throw new InterruptedException();

                if (hand.isEmpty()) {
                    latch.countDown();
                    break;
                }
            }
        }
        catch (InterruptedException ignored) {}
    }
}
