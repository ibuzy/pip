/* Pip's moods. Plain C so the pet logic can pick them without LVGL. */
#pragma once

enum {
    /* the first twelve have debug keys 1..9 0 - = */
    PIP_NEUTRAL, PIP_HAPPY, PIP_SAD, PIP_ANGRY, PIP_SURPRISED, PIP_SLEEPY, PIP_ASLEEP, PIP_SKEPTICAL,
    PIP_CURIOUS, PIP_LOVE, PIP_DIZZY, PIP_OUCH,
    /* body */
    PIP_STONED, PIP_PINKEYE, PIP_NAUSEOUS, PIP_SICK, PIP_TIRED, PIP_EXHAUSTED,
    /* anger, from mild to red */
    PIP_ANNOYED, PIP_FURIOUS, PIP_RAGE, PIP_SWEARING, PIP_INDIGNANT, PIP_BELLIGERENT, PIP_HURT,
    /* dark side */
    PIP_DISGUSTED, PIP_SUSPICIOUS, PIP_CYNICAL, PIP_AFRAID, PIP_NERVOUS, PIP_DESPONDENT, PIP_LONELY, PIP_GLOOMY, PIP_DULL,
    PIP_SHY, PIP_SMUG, PIP_BORED, PIP_SHOCKED, PIP_DISMAYED, PIP_PUZZLED,
    /* bright side */
    PIP_AMAZED, PIP_CHEEKY, PIP_CONTENT, PIP_COMFY,
    /* answers: a nod, a head shake */
    PIP_YES, PIP_NO,
    /* rare cards beside stoned and pinkeye (pet.c deals them by what his day has been like) */
    PIP_ALLERGIC, PIP_FROZEN, PIP_OVERHEATED, PIP_SMITTEN, PIP_HYPNOTIZED, PIP_HYPER, PIP_ZOMBIE,
    /* feelings things you do to him bring out (pip.c): swung, a finger resting on him, teased, the day's walk done,
       a finger to follow, long stroking, peekaboo, the world the right way up again, tickled, fed when hungry */
    PIP_EXCITED, PIP_DREAMY, PIP_POUTY, PIP_PROUD, PIP_FOCUSED, PIP_TOUCHED, PIP_PLAYFUL, PIP_RELIEVED, PIP_LAUGHING, PIP_GRATEFUL,
    PIP_DANCING, /* music with a beat on the mic (mic.c mic_music): he bobs and nods in time */
    PIP_TUMBLING, /* turned upside down and back, again and again: giddy with it, a loop-the-loop "wheee-oo" */
    PIP_BERSERK,  /* past swearing: he loses it altogether - red, mismatched pinpoint eyes darting, shaking, a hail of
                     grawlix and a censored tantrum (VOICE_RANT) */
    PIP_WHIRLED,  /* a spiral or circles drawn on him: his pupils ride round with the finger (pip.c spiral_feed) */
    PIP_WOOZY,    /* spun round and let go: the pupils go on round by themselves, slowing, his eyes out of step */
    /* everyday faces, seen often (the day's palettes, his own moments, answers to touch): springs, tints and the renderer's
       own features only - no new per-pixel work */
    PIP_IMPATIENT,  /* waiting for you: quick glances at you and away, a tapping little nod */
    PIP_WISTFUL,    /* looking into the distance, a little sad and a little glad, slow */
    PIP_BLISSFUL,   /* eyes squeezed into happy arcs, blushing, breathing slowly */
    PIP_ADORING,    /* big shining pupils on you, a blush */
    PIP_SLY,        /* narrowed eyes and a grin, looking aside: up to something */
    PIP_SHEEPISH,   /* caught out (a burp, a toot, the sponge flung): eyes down and aside, blushing, peeking up at you */
    PIP_DETERMINED, /* flat lids, a hard look straight ahead: game on */
    PIP_EUREKA,     /* "aha!": eyes wide, looking up, a yellow "!" */
    PIP_EYEROLL,    /* rolls his eyes: the gaze sweeps up and over (pip.c update) */
    PIP_FLUSTERED,  /* a red blush, quick blinks, eyes darting */
    /* answers to what you do, newer (pip.c): a palm, two fingers, and the other faces of a joy, a meal, a
       game's end, a bath and a waking - springs and the renderer's features only, like the rest */
    PIP_SQUISHED,   /* a palm laid over him: both eyes squashed flat and wide, squirming (multi-touch) */
    PIP_STRETCHED,  /* two fingers on his eyes drawn apart: eyes pulled wide, pupils outward, "boing" */
    PIP_OVERWHELMED, /* two fingers on him (not his eyes): too many! tiny pupils darting from one to the other, a sweat drop */
    PIP_PINCHED,    /* two fingers on his eyes drawn together: the eyes squeezed in to his nose, crossed, then a pop */
    PIP_BEAMING,    /* joy's other face: big round smiling eyes with a shine, bouncing */
    PIP_CUDDLY,     /* stroked: leans right into your hand, eyes half shut, a blush */
    PIP_EAGER,      /* a biscuit coming: looking up for it, quick little nods */
    PIP_YUMMY,      /* munching: eyes in happy arcs, chewing nods */
    PIP_TRIUMPHANT, /* he beat you: chin high, a shine, a hop */
    PIP_DEFLATED,   /* you beat him: the eyes shrink and droop like a let-down balloon */
    PIP_SPARKLING,  /* scrubbed clean: shining eyes, a fresh pale tint */
    PIP_GROGGY,     /* woken by you: one eye still shut, swaying, unfocused */
    /* shades of the most basic faces (Dec 2026, for the everyday): springs, tints and the renderer's features only, like
       the everyday faces; two sounds of their own each. Kept before the scenes (everything from PIP_STARSTRUCK is a scene) */
    PIP_SERENE,     /* neutral, at peace: soft lids, a faint smile, slow blinks, the head drifting a little */
    PIP_ATTENTIVE,  /* neutral, listening: open, round, on you, the head a little to one side, hardly a glance away */
    PIP_CHEERFUL,   /* happy, sunny: smiling eyes looking up, quick glances, a bouncy little nod */
    PIP_CHIPPER,    /* happy, full of beans: wide open with a shine, quick looks all round, a wink */
    PIP_SMILEY,     /* content, smiling at you: soft arcs, a slight blush, a slow nod */
    PIP_GLUM,       /* sad, a little: lids down at the outer corners, looking down and aside, slow */
    PIP_TEARY,      /* sad, about to cry: brimming eyes with a shine, the brows up in the middle, a quiver */
    PIP_GRUMPY,     /* angry, grumbling: heavy flat lids, looking aside, slow, a pale grey-pink */
    PIP_STERN,      /* angry, firm: level narrowed eyes straight at you, still, no blinking */
    PIP_DROWSY,     /* sleepy, nodding off: heavy lids, the head sinking and coming up, slow blinks */
    PIP_LAZY,       /* sleepy, lounging: half shut, the head lolling over, looking aside, unhurried */
    PIP_STARTLED,   /* surprised, a jolt: wide, small pupils, a quick blink and a shiver */
    PIP_DELIGHTED,  /* surprised and glad: big round eyes, a smile under them, a shine, looking up */
    PIP_INTRIGUED,  /* curious, hooked: one eye wide, the other narrowed, leaning in, looking up and over */
    PIP_PEERING,    /* curious, peering: squinting hard at something close, the pupils in a little */
    PIP_LISTLESS,   /* bored, limp: half lids, unfocused, swaying, almost no blinking */
    PIP_INDIFFERENT, /* bored, couldn't care less: flat lids, looking past you, still */
    PIP_FOND,       /* love, gentle: half-shut smiling eyes on you, a warm blush, swaying slowly */
    PIP_TIMID,      /* shy and scared: small eyes looking up from below, glancing away, a little shrinking */
    PIP_ANXIOUS,    /* scared, worried: brows up, eyes flicking side to side, a faint tremble */
    /* little scenes with pictures round his eyes (ui/sprite.c: hearts, stars, notes... each a small ready-made A8 picture),
       played by pip.c show_face; kind faces all, two sounds of their own each. At most 254 moods: pet_t keeps them in bytes */
    PIP_STARSTRUCK, /* gold stars for pupils, sparks round them */
    PIP_SINGING,    /* eyes shut, swaying to it, coloured notes floating up */
    PIP_KISS,       /* leans in, eyes shut, and a big heart comes at you with three small ones */
    PIP_FLIRTY,     /* a sidelong look, then a wink with a star off it */
    PIP_RAINBOW,    /* his eyes run through every colour, beads of them going round the rim */
    PIP_PEEKING,    /* hides under the lower edge, peers left and right, ducks, pops up: ta-da! */
    PIP_ZEN,        /* afloat, eyes shut, breathing, three little planets round him */
    PIP_SWEETDREAM, /* asleep and happy: blushing, "z z z", a bubble swelling under his nose */
    PIP_MELTING,    /* melts with tenderness: eyes spreading, dripping, hearts over them - and gathers himself again */
    PIP_APPLAUSE,   /* claps his eyes together like hands, stars off every clap, two hops */
    PIP_COOL,       /* sunglasses: blue lenses in gold, nodding to a beat, a gleam across the glass */
    PIP_PUPPY,      /* puppy eyes, looking up, the head to one side, then the other */
    PIP_BUTTERFLY,  /* follows a butterfly; it sits down between his eyes, he goes cross-eyed and smiles, it flies off */
    PIP_BUBBLES,    /* watches soap bubbles rise; each pops, a blink, a laugh */
    PIP_ROBOT,      /* square pupils, an aerial with a lamp, moving in steps */
    PIP_KITTY,      /* ears and slit pupils, kneading, a slow blink: a cat's "I love you" */
    PIP_SILLY,      /* fooling about: eyes swapping sizes, crossing and parting, the head lolling */
    PIP_SNICKER,    /* holds a laugh in with all his might, then it bursts out of him */
    PIP_CAMPFIRE,   /* a little fire below him, its light flickering on his eyes, embers rising */
    PIP_STARGAZING, /* the night sky: twinkling stars, a falling one he follows, a wish with eyes shut */
    PIP_ZAPPED,     /* the cable in: a bolt strikes, lit up, wide and shaking - then bouncing, full of beans */
    PIP_SIPPING,    /* the cable in, thirsty: drinks the charge in gulps, pale turning to a warm green glow, "aah" */
    /* 38 more little scenes with pictures (Nov 2026; show_face): 25 kind, then 13 sad or cross from PIP_RAINCLOUD */
    PIP_XD,             /* helpless with laughter: thin squeezed crescents shaking, tears flying; a snort pops them open */
    PIP_ROFL,           /* rolling on the floor: the head over to one side, to the other, shaking */
    PIP_BOUNCY,         /* bounces like a ball; every fourth hop a somersault */
    PIP_BLOOMING,       /* flowers open one after another above and below him; then their petals fly */
    PIP_HEARTEYES,      /* a heart grows over him and beats, he melts at each beat; it bursts into little hearts */
    PIP_FIREWORKS,      /* a rocket, the eyes after it, a burst - three times */
    PIP_MEDAL,          /* a gold medal on him: a look down at it, chin up, it gleams */
    PIP_DISCO,          /* a mirror ball, spots of light sweeping the floor, and he is dancing */
    PIP_POPEYED,        /* looks, looks again - and his eyes pop out of his head */
    PIP_LIGHTBULB,      /* hm... hm... three dots - and a bulb lights up over him */
    PIP_PAWS,           /* hides his eyes in his paws, peeks round one, hides, peeks again - and comes out, blushing */
    PIP_HELLO,          /* a paw waves, the head to one side; a hop and a wink */
    PIP_KING,           /* a crown: haughty looks; it slips down over his eyes, he tosses it back */
    PIP_ANGEL,          /* a halo, the most innocent eyes there are; a glance aside, whistling: who, me? */
    PIP_IMP,            /* little horns, a grin: he is up to something - rubs along side to side and snickers */
    PIP_JUGGLER,        /* three balls thrown from eye to eye; each catch squashes it, the look follows the highest */
    PIP_BALLOON,        /* a balloon on a string lifts him, swaying; pop! he drops, blinks - and laughs */
    PIP_ICECREAM,       /* two scoops: a lick, a lick - brain freeze! - and bliss */
    PIP_UMBRELLA,       /* rain all round and he is dry under an umbrella, swaying, pleased */
    PIP_STRONGMAN,      /* a barbell: up... it won't... up over his head! holds it shaking, drops it, proud */
    PIP_MAGICIAN,       /* looks into a top hat, abracadabra - puff! bunny ears come up out of it */
    PIP_SUNRISE,        /* the sun comes up below him; he stirs, squints, stretches - good morning */
    PIP_SHEEP,          /* counts sheep over a fence; heavier and heavier, nods off, catches himself */
    PIP_NINJA,          /* a red headband, narrowed eyes; a shuriken - dodged! another - dodged! a cool look */
    PIP_SPROUT,         /* three drops of water, and a sprout comes up on his head: a stem, leaves, a flower. He adores it */
    PIP_RAINCLOUD,      /* a cloud of his own, raining on him; a look up at it, and down again */
    PIP_SOBBING,        /* the waterworks: streams from shut eyes, a puddle rising below */
    PIP_HEARTBROKEN,    /* a heart over him beats - cracks - its halves fall; he watches them go */
    PIP_FUMING,         /* holds it in, reddening and swelling - and steam whistles out at both sides */
    PIP_BURNING,        /* so angry his eyes are on fire */
    PIP_SULKING,        /* turned his back on you: a glance over, "hmf", and away again */
    PIP_SPOOKED,        /* dark: only his pupils glow, darting. A ghost! - eyes wide - it goes by, dark again */
    PIP_TUMBLEWEED,     /* nothing happens. A tumbleweed rolls by. He watches it go. A sigh */
    PIP_LOWBATT,        /* run down: an empty battery blinks over him, the lids sink, he jerks up and sinks again */
    PIP_HUNGRY,         /* dreams of a biscuit: it hangs in a cloud over him, gets bitten - and is gone */
    PIP_KNOCKOUT,       /* out for the count: heavy uneven lids, pupils drifting round, cross-eyed, stars going round */
    PIP_WILTED,         /* a daisy: its petals go one by one, and with them his hopes */
    PIP_SNIFFLES,       /* a cold: a red nose, a striped scarf, sniff... ah... ah... a little sneeze */
    /* the cable pulled out (Nov 2026): by the charge he got */
    PIP_CHARGED,    /* 80% or more: the plug pops out, four green pulses of charge flash through his eyes, a proud stretch */
    PIP_CUTOFF,     /* 30..79%: the plug yanked away, his eyes after it; they go dim and flicker, he leans after it and sighs */
    PIP_EMPTY,      /* under 30%: the plug yanked, his eyes go out like an old TV - a line, a dot - then flicker back on, weak and grey */
    PIP_QUEASY,     /* too much food: green, swaying, his cheeks puff - a retch - woozy, a sweat drop */
    /* New Year (Nov 2026; show_face, sprites only) */
    PIP_NEWTREE,    /* a little fir below him, its lights running, snow falling; the star on top lights - wow - and he beams */
    PIP_WREATH,     /* a Christmas wreath with a red bow comes down on a ribbon, swinging, his eyes after it; it settles, its
                       lights come on - wow - and he sways with it, beaming, snow falling */
    /* teasing scenes (Dec 2026; show_face: springs, the scene offsets and a few ready sprites, no new per-pixel work) */
    PIP_NYANYA,     /* "nya-nya-nya-nya-nyaa!": the head waggling to the chant, the eyes squeezing in turn, a hop at the end */
    PIP_CATCHME,    /* "can't catch me!": both eyes zip to one edge, peek back with a wink, zip to the other, back with a laugh */
    PIP_INNOCENT,   /* "wasn't me": big round eyes up and away, humming to himself (notes float up) - a quick sly glance at you - innocent again */
    PIP_SMIRK,      /* a slow lopsided smirk: one eye narrows, the other waggles its brow twice, a glint */
    PIP_MOCKING,    /* copies you "mi-mi-mi": crossed eyes swapping sizes, bobbing - then a pop and a cheeky wink */
    PIP_GOTCHA,     /* sneaks low looking about... and pops up big right at you - "gotcha!" - sparks, a laugh */
    PIP_SNOOTY,     /* nose in the air, turned away, half shut; a glance back over his shoulder with one eye - and away again */
    PIP_TAUNTING,   /* "come on then!": bouncing like a boxer from side to side, grinning, then beckoning with two winks */
    PIP_SNEAKY,     /* a giggle held in: shaking, swelling, blushing, bubbles escaping - then it bursts out with tears */
    PIP_MAKEFACES,  /* pulls faces: flat, tall, odd sizes, crossed, one up one down - each with a boing - and a grin */
    /* the holidays (Dec 2026, on approval: not in the mood tree yet, nor tied to dates; show_face, sprites only) */
    PIP_VALENTINE,  /* 14 February: a card opens, a heart rises and beats, hearts fly; he hides his eyes, shy, and peeks out */
    PIP_CUPID,      /* 14 February: a heart over him, Cupid's arrow flies into it - it beats - and he melts */
    PIP_EASTEREGG,  /* Easter: paints an egg - a zigzag, a wave, dots one by one, his eyes on the brush - and is proud of it */
    PIP_CHICK,      /* Easter: an egg rocks, cracks, the top pops off - a chick! - he beams at it as it peeps */
    PIP_PRANK,      /* 1 April: "breaks" - eyes sliding apart, odd sizes, interference - snaps back, winks: just kidding! */
    PIP_COSMONAUT,  /* 12 April: in a round glass helmet, weightless, stars about; a little rocket goes by, his eyes after it */
    PIP_PUMPKIN,    /* Halloween: a jack-o'-lantern flickering on his eyes, bats overhead; he ducks - and pops up "BU!" - and laughs */
    PIP_PANCAKES,   /* Maslenitsa: a sun like a blin; blini stack up below, he eats them one by one, happier each time */
    PIP_BOUQUET,    /* 8 March: a bouquet comes up, the flowers open one by one, he holds it out to you - and goes shy */
    PIP_SALUTE,     /* 23 February: a forage cap, a salute, marching on the spot to the drum, fireworks of a salute */
    PIP_SCHOOL,     /* 1 September: round glasses, the school bell, reads a book line by line - "a-ha!" - a bulb lights */
    PIP_PIPDAY,     /* his own birthday: balloons in the shape of his age, a cake; he blows the candles out (blow with him!) */
    /* pokes (Dec 2026): faces for a series of pokes, each answering every poke of it (pip.c poke_series; show_face, springs and
       ready sprites) */
    PIP_JELLY,      /* like jelly: every poke sets his eyes wobbling, squashing and stretching; drops fly off, he giggles */
    PIP_PINBALL,    /* a pinball: a poke knocks his eyes off across the glass, they bounce off its rim - ding! - stars - and settle */
    PIP_COUNTING,   /* counting your pokes: one brow up, a dot over him for each, his look to the finger and back at you */
    PIP_PUFFED,     /* puffed up: each poke blows him bigger and redder, trembling - then "pfff", the air out of him, and a glare */
    PIP_COVERUP,    /* hides: eyes screwed shut, sunk and turned away, flinching at each poke; peeks out with one eye - over? */
    /* the bottom key pressed again and again (Dec 2026; pip_tap) */
    PIP_DOORBELL,   /* "who's there?": each press rings a bell below him, ding-dong; his eyes dart down to it, then all round */
    PIP_PIANO,      /* each press plays the next note of a tune on keys below him; he sings it, eyes shut, swaying to it */
    PIP_NOTLISTENING, /* "not listening!": hands (cups) over his ears, eyes shut, "la-la-la" loud, wagging his head */
    /* the rhythm game (Dec 2026): a face for each of its parts, one of several each game */
    PIP_HEADPHONES, /* grooving to your beat in headphones: eyes half shut, a dip on every beat, notes from the cups */
    PIP_BEATBOX,    /* beatboxing: "boom" a squash of both eyes, "ka" a wink, sound waves off both sides */
    PIP_DRUMMER,    /* a drum below him, two sticks: each beat a stick comes down, the skin flashes; his eyes on it */
    PIP_XYLOPHONE,  /* four coloured bars below him: each beat his eyes hop to one, it lights and sounds its note */
    /* food (Dec 2026): what he is fed falls in, and each is eaten its own way (feed_bite) */
    PIP_APPLE,      /* an apple: three crunching bites to the core, chewing between, the core tossed away */
    PIP_WATERMELON, /* a watermelon slice eaten left to right like a typewriter ("ding!"), then the seeds spat out */
    PIP_NOODLES,    /* a bowl of noodles: two noodles slurped up wriggling, a spot of sauce left on his cheek, steam */
    PIP_DONUT,      /* a glazed doughnut: sniffed, bitten round with sprinkles flying, then a sugar rush */
    PIP_STRAWBERRY, /* a strawberry tossed up and swallowed whole: cheeks full, chewing, then hearts; the green top falls */
    /* dances (Dec 2026): one of them a bout (dance_step), each on the song's own beat (dance_beat), danced without a sound */
    PIP_LALA,       /* "la-la-la": swaying side to side a beat each way, eyes shut happy, a note off every beat, lights round */
    PIP_ROBODANCE,  /* the robot: his eyes snapping to a new pose on every beat, an equaliser jumping under him, an antenna */
    PIP_PARTY,      /* a party: a hop on every beat, the colours changing, a spin at the end of each bar, and stars */
    /* touch by place (Dec 2026, pip.c tickle_place, stroke_place): where he is tickled or stroked, and how */
    PIP_SCRUNCH,    /* tickled on top: a little turtle - head pulled in, eyes sunk and squeezed, squeaky giggles, shivers */
    PIP_WINCELAUGH, /* tickled over one eye: that eye screwed shut and twitching, the other laughing */
    PIP_SQUIRMY,    /* tickled in his side: wriggling, both eyes hopping away from the finger on every "ha" */
    PIP_ITCHY,      /* an itch: his look points at a spot - "there!" - scratched right there, "aaah", eyes shut, bliss */
    PIP_RUFFLED,    /* stroked against the fur (up over his head): a tuft on end, eyes askew, grumbling and giggling, then shakes it off */
    PIP_SCRATCHY,   /* scratched in his side: leans into it, the near eye shut, a leg thumping below like a dog's */
    PIP_ONEEYE,     /* one eye stroked: it closes sleepily, the other open wide, watching you */
    PIP_GOOSEBUMPS, /* a light slow finger: a pleasant shiver, goose bumps running after it, eyes half shut */
    /* the zigzag (Dec 2026, pip.c zz_feed): a finger drawn to and fro */
    PIP_WIPERS,     /* fast across his eyes: they swing after the finger like wipers, drops flying off */
    PIP_ERASED,     /* rubbed out: fast and short over his eyes, they fade a little with every pass - then "poof!" back */
    PIP_CONDUCTOR,  /* slow up and down: conducted, he sings a note at every turn, higher the higher the finger */
    PIP_SAWN,       /* fast up and down between his eyes: sawn in two, the eyes drawn apart - and snapping back together */
    PIP_THUNDER,    /* a zigzag going down is lightning: a cloud, the bolt flashes, he jumps, eyes wide, smoking */
    PIP_SAILING,    /* slow across low down: waves under him, he rocks on them like a little boat */
    PIP_MIMIC,      /* slow across his eyes: a copycat, his head going "no-no-no" after the finger, then a giggle */
    /* rare cards of the day (Dec 2026, pet.c pet_rare_cards): scenes on springs, tints and sprites */
    PIP_MOONSTRUCK, /* a full moon of an evening: silver eyes on the moon over him, stars winking, and now and then "a-woo-oo" */
    PIP_STATUE,     /* left alone for hours, bored stiff: grey stone with specks, still; tries to move - a crack, pebbles, one eye blinks */
    PIP_LEAFFALL,   /* autumn, back from walks: leaves drifting down past him, one lands on his eye, "ffu!" - blown off, a giggle */
    PIP_MOOD_COUNT
};
