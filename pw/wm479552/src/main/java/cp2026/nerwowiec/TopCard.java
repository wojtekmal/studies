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

            // The specification doesn't require that we calculate the time
            // from the start of the game (as in subtract the first value of
            // Clock.nanoTime()) and it's more important to return the correct
            // order of events, so for simplicity we just return the time.
            result = Clock.nanoTime();
        }

        semaphore.release();
        return result;
    }
}
