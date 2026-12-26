//! Settings with a fixed list of values. The number is the place in the menu; `SCORCH.CFG` has the name.

/// `from_int` stops the program for a number that no menu can produce.
macro_rules! choices {
    ($($(#[$doc:meta])* $name:ident { $($(#[$vdoc:meta])* $value:ident = $n:literal),+ $(,)? })+) => {$(
        $(#[$doc])*
        #[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
        pub enum $name {
            #[default]
            $($(#[$vdoc])* $value),+
        }

        impl $name {
            #[must_use]
            #[track_caller]
            pub fn from_int(n: i16) -> Self {
                match n {
                    $($n => Self::$value,)+
                    _ => panic!(concat!(stringify!($name), " has no value {}"), n),
                }
            }

            #[must_use]
            pub const fn to_int(self) -> i16 {
                match self {
                    $(Self::$value => $n),+
                }
            }
        }
    )+};
}

choices! {
    /// `TEAM_MODE`
    TeamMode { None = 0, Standard = 1, Corporate = 2, Vicious = 3 }

    /// `PLAY_MODE`
    PlayMode {
        Sequential = 0,
        Synchronous = 1,
        Simultaneous = 2,
        /// `PLAY_MODE=None` in the file: the original compares one name too many, and the next one is "None" of the teams.
        None = 3,
    }

    /// `PLAY_ORDER`
    PlayOrder {
        Random = 0,
        LosersFirst = 1,
        WinnersFirst = 2,
        RoundRobin = 3,
        /// `PLAY_ORDER=Sequential` in the file: one name too many, the next one belongs to `PLAY_MODE`.
        Sequential = 4,
    }

    /// `ELASTIC`: what a shot does at the edge of the field
    Walls { None = 0, Wrap = 1, Padded = 2, Rubber = 3, Spring = 4, Concrete = 5, Random = 6, Erratic = 7 }

    /// `SKY`
    Sky { Plain = 0, Shaded = 1, Stars = 2, Storm = 3, Sunset = 4, Cavern = 5, Black = 6, Random = 7 }

    /// `SCORING`
    Scoring { Basic = 0, Standard = 1, Greedy = 2 }

    /// `FLY_SOUND`: the pitch follows the speed or the height of the shot
    FlySound { None = 0, Velocity = 1, Position = 2 }

    /// `TALKING_TANKS`
    Talking { Off = 0, Computers = 1, All = 2 }

    /// `EXPLOSION_SCALE`
    BlastScale { Small = 0, Medium = 1, Large = 2 }

    /// `BOMB_ICON`
    BombIcon { Small = 0, Big = 1, Invisible = 2 }
}
