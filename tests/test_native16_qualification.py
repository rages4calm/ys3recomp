"""ABI16 native-gain qualification: a suffix gain must be measured after the prefix."""
import unittest

from scripts import qualify_native16 as q


class Native16QualificationTests(unittest.TestCase):
    def test_prefix_gain_does_not_replace_positive_suffix_gain(self):
        # Whole-route native gain5, but all5 already existed at the prefix.
        old={'native':1005,'interpreted':986,'total':1991}
        new={'native':1010,'interpreted':981,'total':1991}
        prefixes=({'native':1000,'interpreted':981,'total':1981},
                  {'native':1005,'interpreted':976,'total':1981})
        with self.assertRaisesRegex(ValueError,'94800 suffix'):
            q.measured_gain((old,new),prefixes,1)


if __name__=='__main__':unittest.main()
