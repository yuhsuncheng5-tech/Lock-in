// Card selection rules and build changes.

#include "UpgradeSystem.h"
// Group upgrade definitions and player build logic.
namespace upgrades {
// Use level and RNG to fill three choices, spending a reroll only when requested and available.
void Build::deal(int level, std::mt19937 &rng, bool reroll) {
    if (reroll && !rerolls) return;
    std::vector<Card> pool;
    for (int i = 0; i < Stats; ++i)
        if (stat[i] < stats[i].cap) pool.push_back({StatUp, i});
    for (int i = 0; i < Styles; ++i) {
        if (equipped[forms[i].slot] != i)
            pool.push_back({Swap, i});
        else
            for (int j = 0; j < int(rank[i].size()); ++j)
                if (rank[i][j] < forms[i].traits[j].cap) pool.push_back({Enhance, i, j});
    }
    if (level % 5 == 0) {
        if (combo < 3) pool.push_back({Rhythm, 0});
        if (resonance < 2) pool.push_back({Rhythm, 1});
    }
    std::shuffle(pool.begin(), pool.end(), rng);
    if (level == 2 && !reroll) {
        // Show both new projectile families on the first offer.
        // Prioritize Fire and Split swaps in the shuffled pool.
        std::stable_partition(pool.begin(), pool.end(),
                              [](Card c) { return c.kind == Swap && (c.id == Fire || c.id == Split); });
    }
    if (level == 3 && !reroll) {
        // Prefer the first trait of the most recent swap.
        std::stable_partition(pool.begin(), pool.end(),
                              [&](Card c) { return c.kind == Enhance && c.id == lastSwap && c.trait == 0; });
    }
    if (reroll) {
        --rerolls;
        // Move unseen cards ahead of the previous offer.
        std::stable_partition(pool.begin(), pool.end(), [&](Card c) {
            return std::find(cards.begin(), cards.end(), c) == cards.end();
        });
    }
    int n = 0;
    // Move one matching card into the offer, falling back to the first available card.
    auto pick = [&](Kind kind, int id = -1) {
        // Match swaps by slot and other cards by ID when a filter is supplied.
        auto it = std::find_if(pool.begin(), pool.end(), [&](Card c) {
            return c.kind == kind && (id < 0 || (kind == Swap ? int(forms[c.id].slot) : c.id) == id);
        });
        // At least twelve unequipped forms are always available as fallback.
        size_t index = it == pool.end() ? 0 : static_cast<size_t>(it - pool.begin());
        cards[n++] = pool.at(index);
        pool.erase(pool.begin() + index);
    };
    if (level == 2) {
        pick(Swap, Auto);
        pick(Swap, Yellow);
        pick(Swap, Green);
    } else if (level == 3) {
        pick(Enhance, lastSwap);
        pick(StatUp);
        pick(Enhance);
    } else {
        pick(level % 5 == 0 ? Rhythm : StatUp);
        pick(level >= 6 && rng() % 2 ? Enhance : Swap);
        pick(Enhance);
    }
}

// Apply one offered card to the matching stat, slot, trait or rhythm bonus.
void Build::apply(Card c) {
    switch (c.kind) {
    case StatUp:
        ++stat[c.id];
        break;
    case Swap:
        lastSwap = static_cast<Style>(c.id);
        equipped[forms[c.id].slot] = lastSwap;
        break;
    case Enhance:
        ++rank[c.id][c.trait];
        break;
    case Rhythm:
        ++(c.id == 0 ? combo : resonance);
        break;
    }
}
} // namespace upgrades
