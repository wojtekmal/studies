package cp2026.nerwowiec;

import java.util.concurrent.Semaphore;

public class TopCard
{
    private final Semaphore semaphore;
    private int card;

    public TopCard(int card) {
        this.semaphore = new Semaphore(1);
        this.card = card;
    }

    public int get() throws InterruptedException
    {
        semaphore.acquire();
        int result = card;
        semaphore.release();
        return result;
    }

    public long put(int newCard) throws InterruptedException
    {
        // Returns -1 if put is unsuccessful, otherwise returns the time.
        semaphore.acquire();
        long result = -1;

        if (GameRules.isInSequence(card, newCard)) {
            card = newCard;
            result = System.nanoTime();
        }

        semaphore.release();
        return result;
    }
}
